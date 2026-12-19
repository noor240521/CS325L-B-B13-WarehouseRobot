#include <iostream>
#include <queue>
#include <string>
#include <csignal>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <poll.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
using namespace std;

const int TOTAL = 6;                       // total orders
const int ROBOTS = 3;                      // robots working at the same time
const int ZONES = 2;                       // zone 0 = A, zone 1 = B
const char* FIFO_NAME = "/tmp/b13_path_req";

// ---------- shared data (protected by the mutex) ----------
queue<int> orders;                         // orders waiting
int completed = 0;                         // finished orders
int running = 0;                           // robots working now
int robotPid[ROBOTS] = {0, 0, 0};          // pid of each robot slot (0 = free)
int robotOrder[ROBOTS] = {0, 0, 0};        // order each slot is working on
int zoneGroup[ZONES] = {0, 0};             // process group id of each zone (0 = none yet)
int zoneCount[ZONES] = {0, 0};             // robots alive in each zone
bool zoneStopped[ZONES] = {false, false};  // is the zone frozen?
pthread_mutex_t lockData = PTHREAD_MUTEX_INITIALIZER;   // M5: mutex for the data above
pthread_mutex_t lockOut = PTHREAD_MUTEX_INITIALIZER;    // mutex for printing
sem_t idleRobots;                                       // M5: semaphore

int pipefd[2];                             // M2: pipe (robots -> controller)
int fifoFd = -1;                           // M2: FIFO (controller -> Path & Traffic)
bool stdinOpen = true;                     // commands come from stdin
string inputBuffer;                        // part of a command line not finished yet

// ---------- printing ----------
// Print one whole line. The mutex stops lines of different threads from mixing.
void say(const string& text) {
    pthread_mutex_lock(&lockOut);
    cout << text << endl;
    pthread_mutex_unlock(&lockOut);
}

// ---------- M3: signals (handlers only set a flag) ----------
volatile sig_atomic_t childFlag = 0;
volatile sig_atomic_t stopFlag = 0;
void onChild(int sig) { childFlag = 1; }
void onInterrupt(int sig) { stopFlag = 1; }

// ---------- zones ----------
// odd orders go to zone A (0), even orders go to zone B (1)
int zoneOf(int order) { return (order + 1) % 2; }
char zoneLetter(int zone) { return 'A' + zone; }

// ---------- M1: start a robot (fork + exec) ----------
// Extra feature: every robot joins the process group of its zone.
// Must be called while lockData is locked.
void startRobot(int slot, int order) {
    string id = to_string(order);
    int zone = zoneOf(order);

    if (zoneCount[zone] == 0) zoneGroup[zone] = 0;   // zone group is empty: start a new one
    int group = zoneGroup[zone];

    pid_t pid = fork();
    if (pid == 0) {
        setpgid(0, group);                 // child joins the zone group (0 = make a new group)
        close(pipefd[0]);                  // robot does not read the pipe
        dup2(pipefd[1], 1);                // robot's screen output goes into the pipe
        close(pipefd[1]);
        execl("./robot", "robot", id.c_str(), NULL);
        _exit(1);
    }
    setpgid(pid, group);                   // parent does the same, so there is no race
    if (zoneGroup[zone] == 0) zoneGroup[zone] = pid;   // first robot = group leader
    zoneCount[zone]++;
    robotPid[slot] = pid;
    robotOrder[slot] = order;

    if (zoneStopped[zone]) {               // a new robot in a stopped zone stays stopped
        kill(pid, SIGSTOP);
        say("STATE|ORDER|" + to_string(order) + "|STOPPED");
    }
}

// ---------- extra feature: stop or resume one zone ----------
// sig is SIGSTOP or SIGCONT. Must be called while lockData is locked.
void zoneSignal(int zone, int sig) {
    if (zoneGroup[zone] > 0 && zoneCount[zone] > 0) {
        killpg(zoneGroup[zone], sig);      // one call reaches every robot of the zone
    }
    zoneStopped[zone] = (sig == SIGSTOP);

    for (int i = 0; i < ROBOTS; i++) {
        if (robotPid[i] > 0 && zoneOf(robotOrder[i]) == zone) {
            say("STATE|ORDER|" + to_string(robotOrder[i]) + "|"
                + (sig == SIGSTOP ? "STOPPED" : "WORKING"));
        }
    }
    say(string("STATE|ZONE|") + zoneLetter(zone) + "|"
        + (sig == SIGSTOP ? "STOPPED" : "RUNNING"));
}

// one command line: ESTOP, RESUME, ZSTOP A, ZRESUME A (or B)
void handleCommand(string cmd) {
    pthread_mutex_lock(&lockData);
    if (cmd == "ESTOP") {
        say("E-STOP: stopping all zones");
        for (int z = 0; z < ZONES; z++) zoneSignal(z, SIGSTOP);
    } else if (cmd == "RESUME") {
        say("RESUME: continuing all zones");
        for (int z = 0; z < ZONES; z++) zoneSignal(z, SIGCONT);
    } else if (cmd.size() == 7 && cmd.substr(0, 6) == "ZSTOP ") {
        int z = cmd[6] - 'A';
        if (z >= 0 && z < ZONES) zoneSignal(z, SIGSTOP);
    } else if (cmd.size() == 9 && cmd.substr(0, 8) == "ZRESUME ") {
        int z = cmd[8] - 'A';
        if (z >= 0 && z < ZONES) zoneSignal(z, SIGCONT);
    } else {
        say("Unknown command: " + cmd);
    }
    pthread_mutex_unlock(&lockData);
}

// ---------- M4: thread 1 = dispatcher ----------
void* dispatcher(void* arg) {
    for (int i = 0; i < TOTAL; i++) {
        // wait until a robot is idle (semaphore)
        while (sem_trywait(&idleRobots) != 0) {
            if (stopFlag) return NULL;
            usleep(50000);
        }
        if (stopFlag) return NULL;

        pthread_mutex_lock(&lockData);
        int order = orders.front();        // take the next order
        orders.pop();
        int slot = 0;
        while (robotPid[slot] != 0) slot++;    // find a free robot slot
        say("Dispatcher: order " + to_string(order) + " given to a robot");
        startRobot(slot, order);
        running++;
        pthread_mutex_unlock(&lockData);

        // M2: send a path request through the FIFO
        string msg = "PATHREQ|" + to_string(order) + "|A1|B" + to_string(order) + "\n";
        write(fifoFd, msg.c_str(), msg.size());
    }
    return NULL;
}

// ---------- M4: thread 2 = monitor (created DETACHED) ----------
void* monitor(void* arg) {
    while (true) {
        sleep(2);
        pthread_mutex_lock(&lockData);
        say("Monitor: " + to_string(running) + " robots working, "
            + to_string(completed) + "/" + to_string(TOTAL) + " orders done");
        pthread_mutex_unlock(&lockData);
    }
    return NULL;
}

// ---------- reap finished robots (restart killed ones) ----------
void reapRobots() {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        pthread_mutex_lock(&lockData);
        for (int i = 0; i < ROBOTS; i++) {
            if (robotPid[i] == pid) {
                zoneCount[zoneOf(robotOrder[i])]--;     // this robot left its zone
                if (WIFSIGNALED(status) && !stopFlag) {
                    say("Robot for order " + to_string(robotOrder[i]) + " was killed (signal "
                        + to_string(WTERMSIG(status)) + "), restarting it");
                    startRobot(i, robotOrder[i]);
                } else {
                    say("Reaped robot for order " + to_string(robotOrder[i])
                        + " (pid " + to_string(pid) + ")");
                    robotPid[i] = 0;
                    running--;

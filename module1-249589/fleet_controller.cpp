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
pthread_mutex_t lockData = PTHREAD_MUTEX_INITIALIZER;   // M5: mutex
sem_t idleRobots;                                       // M5: semaphore

int pipefd[2];                             // M2: pipe (robots -> controller)
int fifoFd = -1;                           // M2: FIFO (controller -> Path & Traffic)
bool stdinOpen = true;                     // commands come from stdin
string inputBuffer;                        // part of a command line not finished yet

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
// Must be called while the mutex is locked.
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
        cout << "STATE|ORDER|" << order << "|STOPPED" << endl;
    }
}

// ---------- extra feature: stop or resume one zone ----------
// sig is SIGSTOP or SIGCONT. Must be called while the mutex is locked.
void zoneSignal(int zone, int sig) {
    if (zoneGroup[zone] > 0 && zoneCount[zone] > 0) {
        killpg(zoneGroup[zone], sig);      // one call reaches every robot of the zone
    }
    zoneStopped[zone] = (sig == SIGSTOP);

    for (int i = 0; i < ROBOTS; i++) {
        if (robotPid[i] > 0 && zoneOf(robotOrder[i]) == zone) {
            cout << "STATE|ORDER|" << robotOrder[i] << "|"
                 << (sig == SIGSTOP ? "STOPPED" : "WORKING") << endl;
        }
    }
    cout << "STATE|ZONE|" << zoneLetter(zone) << "|"
         << (sig == SIGSTOP ? "STOPPED" : "RUNNING") << endl;
}

// one command line: ESTOP, RESUME, ZSTOP A, ZRESUME A (or B)
void handleCommand(string cmd) {
    pthread_mutex_lock(&lockData);
    if (cmd == "ESTOP") {
        cout << "E-STOP: stopping all zones" << endl;
        for (int z = 0; z < ZONES; z++) zoneSignal(z, SIGSTOP);
    } else if (cmd == "RESUME") {
        cout << "RESUME: continuing all zones" << endl;
        for (int z = 0; z < ZONES; z++) zoneSignal(z, SIGCONT);
    } else if (cmd.size() == 7 && cmd.substr(0, 6) == "ZSTOP ") {
        int z = cmd[6] - 'A';
        if (z >= 0 && z < ZONES) zoneSignal(z, SIGSTOP);
    } else if (cmd.size() == 9 && cmd.substr(0, 8) == "ZRESUME ") {
        int z = cmd[8] - 'A';
        if (z >= 0 && z < ZONES) zoneSignal(z, SIGCONT);
    } else {
        cout << "Unknown command: " << cmd << endl;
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
        cout << "Dispatcher: order " << order << " given to a robot" << endl;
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
        cout << "Monitor: " << running << " robots working, "
             << completed << "/" << TOTAL << " orders done" << endl;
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
                    cout << "Robot for order " << robotOrder[i] << " was killed (signal "
                         << WTERMSIG(status) << "), restarting it" << endl;
                    startRobot(i, robotOrder[i]);
                } else {
                    cout << "Reaped robot for order " << robotOrder[i]
                         << " (pid " << pid << ")" << endl;
                    robotPid[i] = 0;
                    running--;
                    completed++;
                    sem_post(&idleRobots);     // this robot is idle again
                }
            }
        }
        pthread_mutex_unlock(&lockData);
    }
}

// read robot messages (pipe) and commands (stdin), wait at most 'ms' milliseconds
void readInputs(int ms) {
    struct pollfd p[2];
    p[0].fd = pipefd[0];
    p[0].events = POLLIN;
    p[1].fd = stdinOpen ? 0 : -1;          // a negative fd is ignored by poll
    p[1].events = POLLIN;
    if (poll(p, 2, ms) <= 0) return;

    char buffer[200];

    if (p[0].revents & POLLIN) {
        int n = read(pipefd[0], buffer, 199);
        if (n > 0) {
            buffer[n] = '\0';
            pthread_mutex_lock(&lockData); cout << "[Controller got] " << buffer; pthread_mutex_unlock(&lockData);
        }
    }

    if (p[1].revents & (POLLIN | POLLHUP)) {
        int n = read(0, buffer, 199);
        if (n <= 0) {
            stdinOpen = false;             // stdin closed: stop listening
        } else {
            inputBuffer.append(buffer, n);
            size_t pos;
            while ((pos = inputBuffer.find('\n')) != string::npos) {
                string line = inputBuffer.substr(0, pos);
                inputBuffer.erase(0, pos + 1);
                if (!line.empty()) handleCommand(line);
            }
        }
    }
}

int main() {
    cout << unitbuf;                       // send output right away (the GUI reads it)
    signal(SIGCHLD, onChild);
    signal(SIGINT, onInterrupt);

    mkfifo(FIFO_NAME, 0666);
    // O_RDWR so the controller does not wait for the other module to open the FIFO
    fifoFd = open(FIFO_NAME, O_RDWR | O_CLOEXEC);
    pipe(pipefd);

    for (int i = 1; i <= TOTAL; i++) orders.push(i);
    sem_init(&idleRobots, 0, ROBOTS);

    // M4: the monitor thread uses a non-default attribute (detached)
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    pthread_t dispatcherThread, monitorThread;
    pthread_create(&dispatcherThread, NULL, dispatcher, NULL);
    pthread_create(&monitorThread, &attr, monitor, NULL);

    // Main loop: read messages and commands, reap finished robots
    while (!stopFlag) {
        pthread_mutex_lock(&lockData);
        bool done = (completed == TOTAL);
        pthread_mutex_unlock(&lockData);
        if (done) break;

        if (childFlag) {
            childFlag = 0;
            reapRobots();
        }
        readInputs(200);
    }

    pthread_join(dispatcherThread, NULL);

    if (stopFlag) {
        cout << "Ctrl+C received: stopping all robots..." << endl;
        pthread_mutex_lock(&lockData);
        for (int i = 0; i < ROBOTS; i++) {
            if (robotPid[i] > 0) {
                kill(robotPid[i], SIGCONT);    // a stopped robot must be continued first
                kill(robotPid[i], SIGTERM);    // then it can act on SIGTERM
            }
        }
        pthread_mutex_unlock(&lockData);
    }

    while (waitpid(-1, NULL, 0) > 0) { }   // reap everything: no zombies
    readInputs(0);                         // read any last messages

    // clean up
    close(pipefd[0]);
    close(pipefd[1]);
    close(fifoFd);
    unlink(FIFO_NAME);                     // remove the FIFO
    sem_destroy(&idleRobots);

    if (stopFlag) cout << "Clean exit after Ctrl+C" << endl;
    else cout << "All orders done" << endl;
    return 0;
}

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
const char* FIFO_NAME = "/tmp/b13_path_req";

// ---------- shared data (protected by the mutex) ----------
queue<int> orders;                         // orders waiting
int completed = 0;                         // finished orders
int running = 0;                           // robots working now
int robotPid[ROBOTS] = {0, 0, 0};          // pid of each robot slot (0 = free)
int robotOrder[ROBOTS] = {0, 0, 0};        // order each slot is working on
pthread_mutex_t lockData = PTHREAD_MUTEX_INITIALIZER;   // M5: mutex
sem_t idleRobots;                                       // M5: semaphore

int pipefd[2];                             // M2: pipe (robots -> controller)
int fifoFd = -1;                           // M2: FIFO (controller -> Path & Traffic)

// ---------- M3: signals (handlers only set a flag) ----------
volatile sig_atomic_t childFlag = 0;
volatile sig_atomic_t stopFlag = 0;
void onChild(int sig) { childFlag = 1; }
void onInterrupt(int sig) { stopFlag = 1; }

// ---------- M1: start a robot (fork + exec) ----------
// Must be called while the mutex is locked.
void startRobot(int slot, int order) {
    string id = to_string(order);
    pid_t pid = fork();
    if (pid == 0) {
        close(pipefd[0]);                  // robot does not read the pipe
        dup2(pipefd[1], 1);                // robot's screen output goes into the pipe
        close(pipefd[1]);
        execl("./robot", "robot", id.c_str(), NULL);
        _exit(1);
    }
    robotPid[slot] = pid;
    robotOrder[slot] = order;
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
        startRobot(slot, order);
        running++;
        pthread_mutex_unlock(&lockData);

        cout << "Dispatcher: order " << order << " given to a robot" << endl;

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

// read robot messages from the pipe (waits at most 'ms' milliseconds)
void readPipe(int ms) {
    struct pollfd p;
    p.fd = pipefd[0];
    p.events = POLLIN;
    char buffer[200];
    if (poll(&p, 1, ms) > 0) {
        int n = read(pipefd[0], buffer, 199);
        if (n > 0) {
            buffer[n] = '\0';
            cout << "[Controller got] " << buffer;
        }
    }
}

int main() {
    cout << unitbuf;   // send output right away (the GUI reads it)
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

    // Main loop: read robot messages, reap finished robots
    while (!stopFlag) {
        pthread_mutex_lock(&lockData);
        bool done = (completed == TOTAL);
        pthread_mutex_unlock(&lockData);
        if (done) break;

        if (childFlag) {
            childFlag = 0;
            reapRobots();
        }
        readPipe(200);
    }

    pthread_join(dispatcherThread, NULL);

    if (stopFlag) {
        cout << "Ctrl+C received: stopping all robots..." << endl;
        pthread_mutex_lock(&lockData);
        for (int i = 0; i < ROBOTS; i++) {
            if (robotPid[i] > 0) kill(robotPid[i], SIGTERM);
        }
        pthread_mutex_unlock(&lockData);
    }

    while (waitpid(-1, NULL, 0) > 0) { }   // reap everything: no zombies
    readPipe(0);                           // read any last messages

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

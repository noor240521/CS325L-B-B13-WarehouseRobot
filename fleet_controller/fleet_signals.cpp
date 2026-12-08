#include <iostream>
#include <csignal>
#include <unistd.h>
#include <sys/wait.h>
using namespace std;

volatile sig_atomic_t childFlag = 0;   // set by the SIGCHLD handler
volatile sig_atomic_t stopFlag = 0;    // set by the SIGINT handler

int robotPid[3] = {0, 0, 0};           // pid of each robot (0 = not running)
const char* robotId[3] = {"1", "2", "3"};

// Signal handlers: they only set a flag (this is the safe way)
void onChild(int sig) { childFlag = 1; }
void onInterrupt(int sig) { stopFlag = 1; }

// Start robot number i
void startRobot(int i) {
    pid_t pid = fork();
    if (pid == 0) {
        execl("./robot", "robot", robotId[i], NULL);
        _exit(1);
    }
    robotPid[i] = pid;
    cout << "Started robot " << robotId[i] << " (pid " << pid << ")" << endl;
}

int robotsRunning() {
    int count = 0;
    for (int i = 0; i < 3; i++) {
        if (robotPid[i] != 0) count++;
    }
    return count;
}

// Reap every robot that has finished. Restart it if it was killed.
void reapRobots() {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        for (int i = 0; i < 3; i++) {
            if (robotPid[i] == pid) {
                robotPid[i] = 0;
                if (WIFSIGNALED(status) && !stopFlag) {
                    cout << "Robot " << robotId[i] << " was killed (signal "
                         << WTERMSIG(status) << "), restarting it" << endl;
                    startRobot(i);
                } else {
                    cout << "Reaped robot " << robotId[i] << " (pid " << pid << ")" << endl;
                }
            }
        }
    }
}

int main() {
    signal(SIGCHLD, onChild);        // custom handler for SIGCHLD
    signal(SIGINT, onInterrupt);     // custom handler for Ctrl+C

    for (int i = 0; i < 3; i++) {
        startRobot(i);
    }

    // Main loop: runs until all robots are done or Ctrl+C is pressed
    while (robotsRunning() > 0) {
        if (stopFlag) break;
        if (childFlag) {
            childFlag = 0;
            reapRobots();
        }
        usleep(100000);
    }

    // Ctrl+C: stop the robots that are still running
    if (stopFlag) {
        cout << "Ctrl+C received: stopping all robots..." << endl;
        for (int i = 0; i < 3; i++) {
            if (robotPid[i] > 0) kill(robotPid[i], SIGTERM);
        }
    }

    // Wait for every remaining child, so no zombie is left
    while (waitpid(-1, NULL, 0) > 0) { }

    if (stopFlag) cout << "Clean exit after Ctrl+C" << endl;
    else cout << "All robots done" << endl;
    return 0;
}

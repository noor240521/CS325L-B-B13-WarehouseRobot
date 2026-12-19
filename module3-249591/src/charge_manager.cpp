
#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <cstdlib>
#include <map>
#include <queue>
#include <thread>
#include <chrono>
#include <string>
#include <sstream>
#include <csignal>

using namespace std;

const int TOTAL_BAYS = 2;
const char* FIFO = "/tmp/b13_charge_req";

queue<int> waitingRobots;
map<pid_t, int> activeRobots;

volatile sig_atomic_t running = 1;

void handleSignal(int signal) {
    running = 0;
}

void startRobot(int robotID) {

    pid_t pid = fork();

    if (pid == 0) {

        cout << "Starting Robot " << robotID << endl;

        execl("./output/charger",
              "./output/charger",
              to_string(robotID).c_str(),
              (char*)NULL);

        perror("Exec failed");
        exit(1);
    }

    else if (pid > 0) {

        activeRobots[pid] = robotID;

        cout << "Robot " << robotID
             << " assigned to charging bay. PID: "
             << pid << endl;
    }

    else {
        perror("Fork failed");
    }
}

int main() {

    signal(SIGINT, handleSignal);

    mkfifo(FIFO, 0666);

    int fd = open(FIFO, O_RDWR | O_NONBLOCK);

    if (fd == -1) {
        perror("FIFO open failed");
        return 1;
    }

    cout << "Warehouse Charging Manager Started\n";
    cout << "Waiting for charging requests...\n";

    string pendingData;

    while (running) {

        // Receive charging requests from FIFO
        char buffer[256];

        int bytes = read(fd, buffer, sizeof(buffer));

        if (bytes > 0) {

            pendingData.append(buffer, bytes);

            size_t position;

            while ((position = pendingData.find('\n'))
                   != string::npos) {

                string message = pendingData.substr(0, position);
                pendingData.erase(0, position + 1);

                if (message.rfind("CHARGE_REQ|", 0) == 0) {

                    try {
                        int robotID = stoi(message.substr(11));

                        waitingRobots.push(robotID);

                        cout << "Charging request received for Robot "
                             << robotID << endl;
                    }
                    catch (...) {
                        cout << "Invalid charging request!\n";
                    }
                }
            }
        }

        // Assign available charging bays
        while (activeRobots.size() < TOTAL_BAYS &&
               !waitingRobots.empty()) {

            int robotID = waitingRobots.front();
            waitingRobots.pop();

            startRobot(robotID);
        }

        // Check completed or crashed robots
        int status;
        pid_t finishedPID;

        while ((finishedPID = waitpid(-1, &status, WNOHANG)) > 0) {

            auto it = activeRobots.find(finishedPID);

            if (it != activeRobots.end()) {

                int robotID = it->second;

                cout << "\nRobot " << robotID
                     << " charging process ended.\n";

                if (WIFSIGNALED(status)) {
                    cout << "Robot process stopped unexpectedly.\n";
                }
                else if (WIFEXITED(status) &&
                         WEXITSTATUS(status) != 0) {
                    cout << "Robot exited with an error.\n";
                }
                else {
                    cout << "Charging completed successfully.\n";
                }

                activeRobots.erase(it);

                cout << "Charging bay released!\n";
            }
        }

        this_thread::sleep_for(chrono::milliseconds(100));
    }

    // Stop active chargers when manager receives Ctrl+C
    cout << "\nStopping charging manager...\n";

    for (auto robot : activeRobots) {
        kill(robot.first, SIGTERM);
    }

    for (auto robot : activeRobots) {
        waitpid(robot.first, nullptr, 0);
    }

    close(fd);

    cout << "All active charging processes stopped.\n";
    cout << "Manager stopped.\n";

    return 0;
}


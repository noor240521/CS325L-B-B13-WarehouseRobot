#include <iostream>
#include <cerrno>
#include <sstream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <semaphore.h>
#include <chrono>
#include <pthread.h>
#include <queue>
#include <memory>
#include <future>
#include <csignal>
#include <atomic>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

using namespace std;

const size_t CUSTOM_STACK_SIZE = 1024 * 1024;
const int RESERVATION_TIMEOUT = 5;

volatile sig_atomic_t alarmFlag = 0;
atomic<bool> stopFlag(false);

mutex reservationMutex;
mutex outputMutex;
condition_variable cellAvailable;

int reservation[10][10];
chrono::steady_clock::time_point reservationTime[10][10];

sem_t zoneSemaphore[2];

atomic<bool> trafficStop(false);
atomic<bool> zoneStop(false);

atomic<bool> emergencyPaused(false);
atomic<bool> zonePaused[2] = {false, false};

mutex pauseMutex;
condition_variable pauseCondition;

sigset_t controlSignalSet;
int signalWakeSignal = SIGRTMIN + 4;

struct MoveRequest {
    int robot;
    int x;
    int y;
    promise<void> completed;
};

queue<shared_ptr<MoveRequest>> trafficQueue;
mutex trafficMutex;
condition_variable trafficCondition;

queue<shared_ptr<MoveRequest>> zoneQueues[2];
mutex zoneMutex[2];
condition_variable zoneCondition[2];

// Movement workers allow both robots to compete for cells.
vector<thread> movementWorkers[2];
mutex movementWorkersMutex[2];

int zoneIDs[2] = {0, 1};

bool waitForZonePermission(int zone) {
    unique_lock<mutex> lock(pauseMutex);

    pauseCondition.wait(lock, [&]() {
        return stopFlag ||
            (!emergencyPaused.load() && !zonePaused[zone].load());
    });

    return !stopFlag;
}
void alarmHandler(int signal) {
    alarmFlag = 1;
}

void printMessage(const string& message) {
    lock_guard<mutex> lock(outputMutex);
    cout << message << endl;
}

// Reserve a cell.
bool reserveCell(int robot, int x, int y) {
    unique_lock<mutex> lock(reservationMutex);

    if (reservation[x][y] != -1) {
        lock.unlock();

        printMessage(
            "Robot " + to_string(robot) +
            " waiting for cell (" +
            to_string(x) + "," + to_string(y) + ")"
        );

        lock.lock();

        cellAvailable.wait(lock, [&]() {
            return reservation[x][y] == -1 || stopFlag;
        });
    }

    if (stopFlag) {
        return false;
    }

    reservation[x][y] = robot;
    reservationTime[x][y] = chrono::steady_clock::now();

    return true;
}

// Release a cell.
void releaseCell(int robot, int x, int y) {
    {
        lock_guard<mutex> lock(reservationMutex);

        if (reservation[x][y] == robot) {
            reservation[x][y] = -1;
        }
    }

    cellAvailable.notify_all();
}

// Check timed-out reservations.
void checkReservations() {
    vector<string> messages;

    {
        lock_guard<mutex> lock(reservationMutex);

        auto now = chrono::steady_clock::now();

        for (int x = 0; x < 10; x++) {
            for (int y = 0; y < 10; y++) {

                if (reservation[x][y] != -1) {

                    auto elapsed =
                        chrono::duration_cast<chrono::seconds>(
                            now - reservationTime[x][y]
                        ).count();

                    if (elapsed >= RESERVATION_TIMEOUT) {

                        int robot = reservation[x][y];

                        messages.push_back(
                            "Timeout: Robot " +
                            to_string(robot) +
                            " released cell (" +
                            to_string(x) + "," +
                            to_string(y) + ")"
                        );

                        reservation[x][y] = -1;
                    }
                }
            }
        }
    }

    for (const auto& message : messages) {
        printMessage(message);
    }

    if (!messages.empty()) {
        cellAvailable.notify_all();
    }
}

// Watchdog handles signal flags outside signal handlers.
void signalWatchdog() {
    printMessage("Dedicated signal receiver started.");
    printMessage("SIGALRM checks reservations every 2 seconds.");

    alarm(2);

    while (!stopFlag) {
        timespec timeout{};
        timeout.tv_sec = 0;
        timeout.tv_nsec = 100000000;

        int received = sigtimedwait(
            &controlSignalSet, nullptr, &timeout
        );

        if (received == SIGINT) {
            stopFlag = true;
            printMessage("SIGINT received: Starting clean shutdown.");
        }
        else if (received == SIGUSR1) {
            emergencyPaused = true;
            printMessage("EMERGENCY STOP: Both robot zones paused.");
        }
        else if (received == SIGUSR2) {
            emergencyPaused = false;
            printMessage("EMERGENCY RESUME: Both robot zones resumed.");
            pauseCondition.notify_all();
        }
        else if (received == SIGRTMIN) {
            zonePaused[0] = true;
            printMessage("ZONE 0 STOP: Robot movement paused.");
        }
        else if (received == SIGRTMIN + 1) {
            zonePaused[0] = false;
            printMessage("ZONE 0 RESUME: Robot movement resumed.");
            pauseCondition.notify_all();
        }
        else if (received == SIGRTMIN + 2) {
            zonePaused[1] = true;
            printMessage("ZONE 1 STOP: Robot movement paused.");
        }
        else if (received == SIGRTMIN + 3) {
            zonePaused[1] = false;
            printMessage("ZONE 1 RESUME: Robot movement resumed.");
            pauseCondition.notify_all();
        }
        else if (received == signalWakeSignal && stopFlag) {
            break;
        }
        else if (received == -1 && errno != EAGAIN && errno != EINTR) {
            printMessage("Signal receiver encountered an error.");
        }

        if (alarmFlag) {
            alarmFlag = 0;
            printMessage("SIGALRM received: Checking reservations...");
            checkReservations();
            alarm(2);
        }
    }

    alarm(0);
    cellAvailable.notify_all();
    pauseCondition.notify_all();

    printMessage("Signal receiver stopped.");
}

// One POSIX thread per zone.
void* zoneThread(void* argument) {
    int zone = *static_cast<int*>(argument);

    printMessage(
        "Zone " + to_string(zone) + " thread started."
    );

    while (true) {
        shared_ptr<MoveRequest> request;

        {
            unique_lock<mutex> lock(zoneMutex[zone]);

            zoneCondition[zone].wait(lock, [&]() {
                return zoneStop || !zoneQueues[zone].empty();
            });

            if (zoneQueues[zone].empty() && zoneStop) {
                break;
            }

            request = zoneQueues[zone].front();
            zoneQueues[zone].pop();
        }

        // Dispatch movement independently so both robots
        // can compete for the same cell.
        lock_guard<mutex> workersLock(movementWorkersMutex[zone]);

        movementWorkers[zone].emplace_back([request, zone]() {

            if (!waitForZonePermission(zone)) {
                request->completed.set_value();
                return;
            }

            while (sem_wait(&zoneSemaphore[zone]) == -1) {
                if (errno != EINTR || stopFlag) {
                    request->completed.set_value();
                    return;
                }
            }

            bool completedMovement = false;

            while (!stopFlag && !completedMovement) {

                if (!waitForZonePermission(zone)) {
                    break;
                }

                bool reserved = reserveCell(
                    request->robot,
                    request->x,
                    request->y
                );

                if (!reserved) {
                    break;
                }

                // If a pause arrived while waiting for the cell,
                // release it before waiting for permission.
                if (emergencyPaused.load() ||
                    zonePaused[zone].load()) {

                    releaseCell(
                        request->robot,
                        request->x,
                        request->y
                    );

                    continue;
                }

                printMessage(
                    "Zone " + to_string(zone) +
                    ": Robot " + to_string(request->robot) +
                    " moving to (" +
                    to_string(request->x) + "," +
                    to_string(request->y) + ")"
                );

                // Reservation is held only during active movement.
                this_thread::sleep_for(
                    chrono::milliseconds(2000)
                );

                releaseCell(
                    request->robot,
                    request->x,
                    request->y
                );

                completedMovement = true;
            }

            sem_post(&zoneSemaphore[zone]);
            request->completed.set_value();
        });
    }

    printMessage(
        "Zone " + to_string(zone) + " thread stopped."
    );

    return nullptr;
}

// Traffic thread dispatches requests to zones.
void* trafficManagerThread(void*) {
    printMessage("Traffic management thread started.");

    while (true) {
        shared_ptr<MoveRequest> request;

        {
            unique_lock<mutex> lock(trafficMutex);

            trafficCondition.wait(lock, []() {
                return trafficStop || !trafficQueue.empty();
            });

            if (trafficQueue.empty() && trafficStop) {
                break;
            }

            request = trafficQueue.front();
            trafficQueue.pop();
        }

        int zone = request->x < 5 ? 0 : 1;

        {
            lock_guard<mutex> lock(zoneMutex[zone]);
            zoneQueues[zone].push(request);
        }

        zoneCondition[zone].notify_one();
    }

    printMessage("Traffic management thread stopped.");

    return nullptr;
}

// Robot threads send movement requests.
void robotMovement(
    int robot,
    const vector<pair<int, int>>& path
) {
    for (auto cell : path) {

        if (stopFlag) {
            break;
        }

        auto request = make_shared<MoveRequest>();

        request->robot = robot;
        request->x = cell.first;
        request->y = cell.second;

        future<void> completion =
            request->completed.get_future();

        {
            lock_guard<mutex> lock(trafficMutex);

            if (stopFlag) {
                break;
            }

            trafficQueue.push(request);
        }

        trafficCondition.notify_one();

        completion.get();
    }

    if (stopFlag) {
        printMessage(
            "Robot " + to_string(robot) + " stopped by SIGINT."
        );
    } else {
        printMessage(
            "Robot " + to_string(robot) + " completed its route."
        );
    }
}

int main() {

    sigemptyset(&controlSignalSet);

    sigaddset(&controlSignalSet, SIGINT);
    sigaddset(&controlSignalSet, SIGUSR1);
    sigaddset(&controlSignalSet, SIGUSR2);
    sigaddset(&controlSignalSet, SIGRTMIN);
    sigaddset(&controlSignalSet, SIGRTMIN + 1);
    sigaddset(&controlSignalSet, SIGRTMIN + 2);
    sigaddset(&controlSignalSet, SIGRTMIN + 3);
    sigaddset(&controlSignalSet, signalWakeSignal);

    if (pthread_sigmask(
            SIG_BLOCK, &controlSignalSet, nullptr) != 0) {
        cerr << "Control signal blocking failed." << endl;
        return 1;
    }

    struct sigaction alarmAction {};

    alarmAction.sa_handler = alarmHandler;
    sigemptyset(&alarmAction.sa_mask);

    if (sigaction(SIGALRM, &alarmAction, nullptr) == -1) {
        cerr << "Signal handler installation failed." << endl;
        return 1;
    }

    int count;

    cout << "WAREHOUSE TRAFFIC MANAGEMENT SYSTEM" << endl;

    if (!(cin >> count) || count <= 0 || count > 100) {
        cerr << "Invalid route length received." << endl;
        return 1;
    }

    vector<pair<int, int>> route;

    for (int i = 0; i < count; i++) {
        int x, y;

        if (!(cin >> x >> y) ||
            x < 0 || x >= 10 ||
            y < 0 || y >= 10) {

            cerr << "Invalid route cell received." << endl;
            return 1;
        }

        route.push_back({x, y});
    }

    // Receive and validate robot permissions through named FIFO.
    const char* fifoPath = "/tmp/memoona_traffic_fifo";

    printMessage("Waiting for FIFO movement permissions...");

    int fifoFd = open(fifoPath, O_RDONLY);

    if (fifoFd == -1) {
        perror("FIFO open for reading");
        return 1;
    }

    string fifoData;
    char fifoBuffer[256];
    ssize_t fifoBytes;

    while ((fifoBytes = read(fifoFd, fifoBuffer,
                             sizeof(fifoBuffer))) > 0) {
        fifoData.append(fifoBuffer, fifoBytes);
    }

    close(fifoFd);

    if (fifoBytes < 0) {
        perror("FIFO read");
        return 1;
    }

    istringstream permissionInput(fifoData);
    string permission1, permission2;

    if (!getline(permissionInput, permission1) ||
        !getline(permissionInput, permission2) ||
        permission1 != "PERMISSION|ROBOT1|MOVE" ||
        permission2 != "PERMISSION|ROBOT2|MOVE") {

        cerr << "Invalid FIFO movement permissions." << endl;
        return 1;
    }

    printMessage("FIFO: Robot 1 movement permission received.");
    printMessage("FIFO: Robot 2 movement permission received.");
    printMessage("FIFO permissions validated successfully.");

    // Initialize reservation table.
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 10; j++) {
            reservation[i][j] = -1;
            reservationTime[i][j] =
                chrono::steady_clock::now();
        }
    }

    if (sem_init(&zoneSemaphore[0], 0, 2) != 0) {
        cerr << "Zone 0 semaphore initialization failed." << endl;
        return 1;
    }

    if (sem_init(&zoneSemaphore[1], 0, 2) != 0) {
        cerr << "Zone 1 semaphore initialization failed." << endl;
        sem_destroy(&zoneSemaphore[0]);
        return 1;
    }

    pthread_attr_t attributes;

    if (pthread_attr_init(&attributes) != 0) {
        cerr << "Thread attribute initialization failed." << endl;
        return 1;
    }

    if (pthread_attr_setstacksize(
            &attributes, CUSTOM_STACK_SIZE) != 0) {

        cerr << "Custom stack size configuration failed." << endl;
        pthread_attr_destroy(&attributes);
        return 1;
    }

    pthread_t zoneThreads[2];
    pthread_t trafficThread;

    cout << "Route received from Process Manager." << endl;
    cout << "Total route cells: " << route.size() << endl;

    cout << "Custom thread stack size: "
         << CUSTOM_STACK_SIZE << " bytes" << endl;

    for (int i = 0; i < 2; i++) {
        if (pthread_create(
                &zoneThreads[i], &attributes,
                zoneThread, &zoneIDs[i]) != 0) {

            cerr << "Zone thread creation failed." << endl;
            return 1;
        }
    }

    if (pthread_create(
            &trafficThread, &attributes,
            trafficManagerThread, nullptr) != 0) {

        cerr << "Traffic thread creation failed." << endl;
        return 1;
    }

    pthread_attr_destroy(&attributes);

    thread watchdog(signalWatchdog);

    printMessage("Starting two robot threads...");

    thread robot1(robotMovement, 1, cref(route));

    this_thread::sleep_for(chrono::milliseconds(100));

    thread robot2(robotMovement, 2, cref(route));

    robot1.join();
    robot2.join();

    bool interrupted = (stopFlag != 0);

    // Stop traffic manager.
    trafficStop = true;
    trafficCondition.notify_all();

    pthread_join(trafficThread, nullptr);

    // Stop zone threads.
    zoneStop = true;

    zoneCondition[0].notify_all();
    zoneCondition[1].notify_all();

    pthread_join(zoneThreads[0], nullptr);
    pthread_join(zoneThreads[1], nullptr);

    // Join all movement workers before destroying shared resources.
    for (int zone = 0; zone < 2; zone++) {
        for (thread& worker : movementWorkers[zone]) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }

    // Stop watchdog.
    stopFlag = 1;
    alarm(0);
    cellAvailable.notify_all();

    pthread_kill(watchdog.native_handle(), signalWakeSignal);
    watchdog.join();

    // Release any remaining reservations.
    {
        lock_guard<mutex> lock(reservationMutex);

        for (int i = 0; i < 10; i++) {
            for (int j = 0; j < 10; j++) {
                reservation[i][j] = -1;
            }
        }
    }

    sem_destroy(&zoneSemaphore[0]);
    sem_destroy(&zoneSemaphore[1]);

    printMessage("All reservations released.");
    printMessage("All zone and traffic threads stopped.");

    if (interrupted) {
        printMessage("Traffic manager stopped by SIGINT.");
    } else {
        printMessage("Traffic management completed successfully.");
    }

    return 0;
}


#include <iostream>
#include <csignal>
#include <unistd.h>
#include <chrono>
#include <thread>
#include <mutex>
#include <vector>

using namespace std;

volatile sig_atomic_t alarmFlag = 0;
volatile sig_atomic_t stopFlag = 0;

mutex reservationMutex;

struct Reservation {
    int robot;
    int x;
    int y;
    chrono::steady_clock::time_point time;
};

vector<Reservation> reservations;

void alarmHandler(int signal) {
    alarmFlag = 1;
}

void interruptHandler(int signal) {
    stopFlag = 1;
}

void checkReservations() {
    lock_guard<mutex> lock(reservationMutex);

    auto now = chrono::steady_clock::now();

    for (auto it = reservations.begin();
         it != reservations.end();) {

        auto elapsed = chrono::duration_cast<chrono::seconds>(
            now - it->time).count();

        if (elapsed >= 5) {
            cout << "Timeout: Robot " << it->robot
                 << " released cell (" << it->x
                 << "," << it->y << ")" << endl;

            it = reservations.erase(it);
        } else {
            ++it;
        }
    }
}

int main() {
    struct sigaction alarmAction {};
    struct sigaction interruptAction {};

    alarmAction.sa_handler = alarmHandler;
    sigemptyset(&alarmAction.sa_mask);

    interruptAction.sa_handler = interruptHandler;
    sigemptyset(&interruptAction.sa_mask);

    sigaction(SIGALRM, &alarmAction, nullptr);
    sigaction(SIGINT, &interruptAction, nullptr);

    {
        lock_guard<mutex> lock(reservationMutex);

        reservations.push_back({
            1, 3, 4, chrono::steady_clock::now()
        });
    }

    cout << "PATH AND TRAFFIC SIGNAL MANAGER" << endl;
    cout << "Reservation created for Robot 1 at (3,4)" << endl;
    cout << "SIGALRM checks every 2 seconds." << endl;
    cout << "Press Ctrl+C for clean shutdown." << endl;

    alarm(2);

    while (!stopFlag) {
        if (alarmFlag) {
            alarmFlag = 0;

            cout << "\nSIGALRM received: Checking reservations..."
                 << endl;

            checkReservations();

            alarm(2);
        }

        this_thread::sleep_for(chrono::milliseconds(100));
    }

    alarm(0);

    cout << "\nSIGINT received: Cleaning up..." << endl;

    {
        lock_guard<mutex> lock(reservationMutex);
        reservations.clear();
    }

    cout << "All reservations released." << endl;
    cout << "Traffic manager stopped successfully." << endl;

    return 0;
}

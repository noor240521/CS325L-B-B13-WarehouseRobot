
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <cctype>

using namespace std;

mutex mtx;
condition_variable cv;

bool paused = false;
bool stopped = false;

void chargingTimer() {
    int battery = 0;

    while (battery < 100) {
        unique_lock<mutex> lock(mtx);

        cv.wait(lock, [] {
            return !paused || stopped;
        });

        if (stopped)
            break;

        cout << "Charging: " << battery + 10 << "%" << endl;

        if (cv.wait_for(lock, chrono::seconds(2), [] {
            return paused || stopped;
        })) {
            if (stopped)
                break;
            continue;
        }

        battery += 10;
    }

    cout << "Charging timer finished.\n";
}

int main() {
    thread charger(chargingTimer);

    cout << "\nCommands:\n";
    cout << "P = Pause charging\n";
    cout << "R = Resume charging\n";
    cout << "S = Stop charging\n";

    char command;

    while (cin >> command) {
        command = toupper(command);

        if (command == 'P') {
            {
                lock_guard<mutex> lock(mtx);
                paused = true;
            }
            cout << "Charging paused.\n";
        }
        else if (command == 'R') {
            {
                lock_guard<mutex> lock(mtx);
                paused = false;
            }
            cv.notify_one();
            cout << "Charging resumed.\n";
        }
        else if (command == 'S') {
            {
                lock_guard<mutex> lock(mtx);
                stopped = true;
                paused = false;
            }
            cv.notify_one();
            break;
        }
        else {
            cout << "Invalid command. Use P, R or S.\n";
        }
    }

    {
        lock_guard<mutex> lock(mtx);
        stopped = true;
        paused = false;
    }

    cv.notify_one();
    charger.join();

    cout << "Charging program closed safely.\n";

    return 0;
}


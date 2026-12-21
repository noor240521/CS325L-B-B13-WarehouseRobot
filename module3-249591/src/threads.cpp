#include <iostream>
#include <thread>
#include <chrono>
#include <mutex>

using namespace std;

mutex printMutex;

void stockUpdater() {
    for (int i = 1; i <= 5; i++) {
        {
            lock_guard<mutex> lock(printMutex);
            cout << "Stock Updater Thread: Checking inventory... "
                 << i << endl;
        }
        this_thread::sleep_for(chrono::seconds(2));
    }
}

void chargeMonitor() {
    for (int i = 1; i <= 5; i++) {
        {
            lock_guard<mutex> lock(printMutex);
            cout << "Charge Monitor Thread: Checking charging bays... "
                 << i << endl;
        }
        this_thread::sleep_for(chrono::seconds(3));
    }
}

int main() {
    cout << "Creating two warehouse threads..." << endl;

    thread t1(stockUpdater);
    thread t2(chargeMonitor);

    cout << "Both threads created successfully." << endl;

    t1.join();
    t2.join();

    cout << "Both threads completed successfully." << endl;

    return 0;
}

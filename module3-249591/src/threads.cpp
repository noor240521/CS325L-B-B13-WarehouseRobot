
#include <iostream>
#include <thread>
#include <chrono>

using namespace std;

void stockUpdater() {

    for (int i = 1; i <= 5; i++) {

        cout << "Stock Updater: Checking inventory..."
             << endl;

        this_thread::sleep_for(chrono::seconds(2));
    }
}

void chargeMonitor() {

    for (int i = 1; i <= 5; i++) {

        cout << "Charge Monitor: Checking charging bays..."
             << endl;

        this_thread::sleep_for(chrono::seconds(3));
    }
}

int main() {

    thread t1(stockUpdater);
    thread t2(chargeMonitor);

    t2.detach();

    t1.join();

    this_thread::sleep_for(chrono::seconds(1));

    cout << "Main program completed.\n";

    return 0;
}

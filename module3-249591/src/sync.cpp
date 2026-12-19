
#include <iostream>
#include <thread>
#include <semaphore.h>
#include <mutex>
#include <chrono>

using namespace std;

sem_t bays;
mutex stockMutex;

void robotCharging(int id) {

    cout << "Robot " << id
         << " waiting for charging bay...\n";

    sem_wait(&bays);

    cout << "Robot " << id
         << " started charging.\n";

    this_thread::sleep_for(chrono::seconds(4));

    cout << "Robot " << id
         << " completed charging.\n";

    sem_post(&bays);
}

void updateStock() {

    lock_guard<mutex> lock(stockMutex);

    cout << "Stock table updated safely.\n";
}

int main() {

    sem_init(&bays, 0, 2);

    thread r1(robotCharging, 101);
    thread r2(robotCharging, 102);
    thread r3(robotCharging, 103);

    thread stockThread(updateStock);

    r1.join();
    r2.join();
    r3.join();

    stockThread.join();

    sem_destroy(&bays);

    return 0;
}

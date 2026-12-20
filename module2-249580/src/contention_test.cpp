#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>

using namespace std;

mutex reservationMutex;
condition_variable cellAvailable;

int reservedBy = 0;

void robot(int id)
{
    unique_lock<mutex> lock(reservationMutex);

    cout << "Robot " << id << " requesting cell (3,4)..." << endl;

    if (reservedBy != 0)
        cout << "Robot " << id << " waiting: cell already reserved." << endl;

    cellAvailable.wait(lock, [] {
        return reservedBy == 0;
    });

    reservedBy = id;

    cout << "Robot " << id << " successfully reserved cell (3,4)." << endl;

    lock.unlock();

    this_thread::sleep_for(chrono::seconds(3));

    lock.lock();

    reservedBy = 0;

    cout << "Robot " << id << " released cell (3,4)." << endl;

    lock.unlock();
    cellAvailable.notify_one();
}

int main()
{
    cout << "WAREHOUSE SAME-CELL CONTENTION TEST" << endl;

    thread robot1(robot, 1);

    this_thread::sleep_for(chrono::milliseconds(300));

    thread robot2(robot, 2);

    robot1.join();
    robot2.join();

    cout << "\nContention test completed successfully." << endl;

    return 0;
}

#include <iostream>
#include <queue>
#include <string>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <sys/wait.h>
using namespace std;

const int TOTAL = 6;                  // number of orders

queue<int> orders;                    // shared data: orders waiting
int completed = 0;                    // shared data: finished orders
pthread_mutex_t lockData = PTHREAD_MUTEX_INITIALIZER;   // mutex: protects the two above
sem_t idleRobots;                     // semaphore: counts idle robots

// Thread 1: gives each order to a robot (starts a robot process)
void* dispatcher(void* arg) {
    for (int i = 0; i < TOTAL; i++) {
        sem_wait(&idleRobots);                 // wait until a robot is idle

        pthread_mutex_lock(&lockData);
        int order = orders.front();            // take the next order
        orders.pop();
        pthread_mutex_unlock(&lockData);

        cout << "Dispatcher: order " << order << " given to a robot" << endl;

        pid_t pid = fork();
        if (pid == 0) {
            string id = to_string(order);
            execl("./robot", "robot", id.c_str(), NULL);
            _exit(1);
        }
    }
    return NULL;
}

// Thread 2 (detached): notices when a robot finishes
void* monitor(void* arg) {
    while (true) {
        pid_t pid = wait(NULL);                // reap a finished robot
        if (pid > 0) {
            pthread_mutex_lock(&lockData);
            completed++;
            cout << "Monitor: robot pid " << pid << " finished ("
                 << completed << "/" << TOTAL << ")" << endl;
            pthread_mutex_unlock(&lockData);

            sem_post(&idleRobots);             // that robot is idle again
        } else {
            usleep(100000);                    // no robots running right now
        }
    }
    return NULL;
}

int main() {
    // fill the order list (no other thread exists yet)
    for (int i = 1; i <= TOTAL; i++) {
        orders.push(i);
    }

    sem_init(&idleRobots, 0, 3);               // 3 robots are idle at the start

    // thread attribute: the monitor thread is created DETACHED
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    pthread_t dispatcherThread, monitorThread;
    pthread_create(&dispatcherThread, NULL, dispatcher, NULL);
    pthread_create(&monitorThread, &attr, monitor, NULL);

    pthread_join(dispatcherThread, NULL);      // wait for the dispatcher

    // wait until all orders are finished
    while (true) {
        pthread_mutex_lock(&lockData);
        int c = completed;
        pthread_mutex_unlock(&lockData);
        if (c == TOTAL) break;
        sleep(1);
    }

    cout << "All orders done" << endl;
    sem_destroy(&idleRobots);
    return 0;
}


#include <iostream>
#include <csignal>
#include <unistd.h>

using namespace std;

volatile sig_atomic_t lowBattery = 0;
volatile sig_atomic_t stopProgram = 0;

void batteryHandler(int sig) {
    lowBattery = 1;
}

void exitHandler(int sig) {
    stopProgram = 1;
}

int main() {

    signal(SIGUSR2, batteryHandler);
    signal(SIGINT, exitHandler);

    cout << "Inventory Manager Running\n";
    cout << "PID: " << getpid() << endl;

    while (!stopProgram) {

        if (lowBattery) {
            cout << "WARNING: Robot battery is low!\n";
            lowBattery = 0;
        }

        sleep(1);
    }

    cout << "Cleaning resources...\n";
    cout << "Program closed safely.\n";

    return 0;
}

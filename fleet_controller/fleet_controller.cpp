#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
using namespace std;

// The Fleet Controller: starts 3 robots, then waits for all of them.
int main() {
    const char* ids[3] = {"1", "2", "3"};

    // Start the robots (fork + exec)
    for (int i = 0; i < 3; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            // This is the child: turn it into a robot program
            execl("./robot", "robot", ids[i], NULL);
            cout << "exec failed" << endl;
            return 1;
        }
        cout << "Started robot " << ids[i] << " (pid " << pid << ")" << endl;
    }

    // Wait for each robot to finish (this prevents zombies)
    for (int i = 0; i < 3; i++) {
        pid_t done = wait(NULL);
        cout << "Reaped pid " << done << endl;
    }
    return 0;
}

#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
using namespace std;

// Fleet Controller: starts 3 robots and reads their messages through a pipe.
int main() {
    const char* ids[3] = {"1", "2", "3"};

    // Make a pipe: robots write into it, the controller reads from it
    int fd[2];
    pipe(fd);               // fd[0] = read end, fd[1] = write end

    for (int i = 0; i < 3; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            close(fd[0]);           // robot does not read
            dup2(fd[1], 1);         // robot's screen output now goes into the pipe
            close(fd[1]);
            execl("./robot", "robot", ids[i], NULL);
            return 1;
        }
    }

    close(fd[1]);   // controller does not write (needed so reading can finish)

    // Read robot messages until all robots are done
    char buffer[100];
    int n;
    while ((n = read(fd[0], buffer, 99)) > 0) {
        buffer[n] = '\0';
        cout << "[Controller got] " << buffer;
    }
    close(fd[0]);

    // Reap all robots
    for (int i = 0; i < 3; i++) {
        pid_t done = wait(NULL);
        cout << "Reaped pid " << done << endl;
    }
    return 0;
}

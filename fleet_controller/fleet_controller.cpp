#include <iostream>
#include <cstring>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
using namespace std;

// Fleet Controller:
// Part 1: starts 3 robots, reads their messages through a PIPE.
// Part 2: sends path requests through a named FIFO.
int main() {
    const char* ids[3] = {"1", "2", "3"};
    const char* fifoName = "/tmp/b13_path_req";

    mkfifo(fifoName, 0666);     // create the FIFO

    // ---- Part 1: pipe ----
    int fd[2];
    pipe(fd);                   // fd[0] = read end, fd[1] = write end

    for (int i = 0; i < 3; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            close(fd[0]);               // robot does not read
            dup2(fd[1], 1);             // robot's screen output goes into the pipe
            close(fd[1]);
            execl("./robot", "robot", ids[i], NULL);
            return 1;
        }
    }

    close(fd[1]);   // controller does not write (needed so reading can finish)

    char buffer[100];
    int n;
    while ((n = read(fd[0], buffer, 99)) > 0) {
        buffer[n] = '\0';
        cout << "[Controller got] " << buffer;
    }
    close(fd[0]);

    for (int i = 0; i < 3; i++) {
        pid_t done = wait(NULL);
        cout << "Reaped pid " << done << endl;
    }

    // ---- Part 2: FIFO ----
    cout << "Waiting for Path & Traffic to open the FIFO..." << endl;
    int ffd = open(fifoName, O_WRONLY);     // waits until a reader opens it

    const char* requests[3] = {
        "PATHREQ|1|A1|B5\n",
        "PATHREQ|2|A2|C3\n",
        "PATHREQ|3|A3|D4\n"
    };
    for (int i = 0; i < 3; i++) {
        write(ffd, requests[i], strlen(requests[i]));
        cout << "Sent: " << requests[i];
    }
    close(ffd);
    unlink(fifoName);       // remove the FIFO when done

    return 0;
}

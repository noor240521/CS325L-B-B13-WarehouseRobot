
#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <cstring>
#include <cstdlib>

using namespace std;

int main() {
    int pipefd[2];

    if (pipe(pipefd) == -1) {
        perror("Pipe");
        return 1;
    }

    pid_t pid = fork();

    if (pid == -1) {
        perror("Fork");
        return 1;
    }

    if (pid == 0) {
        close(pipefd[0]);

        const char *message = "ROUTE|ROBOT1|CELL_2_4";

        write(pipefd[1], message, strlen(message) + 1);

        close(pipefd[1]);
        _exit(0);
    }

    close(pipefd[1]);

    char buffer[100] = {};

    read(pipefd[0], buffer, sizeof(buffer));

    cout << "PIPE COMMUNICATION" << endl;
    cout << "Received: " << buffer << endl;

    close(pipefd[0]);

    waitpid(pid, nullptr, 0);

    const char *fifoPath = "/tmp/memoona_test_fifo";

    unlink(fifoPath);

    if (mkfifo(fifoPath, 0666) == -1) {
        perror("FIFO creation");
        return 1;
    }

    pid = fork();

    if (pid == -1) {
        perror("Fork");
        unlink(fifoPath);
        return 1;
    }

    if (pid == 0) {
        int fd = open(fifoPath, O_WRONLY);

        const char *message = "PERMISSION|ROBOT1|MOVE";

        write(fd, message, strlen(message) + 1);

        close(fd);
        _exit(0);
    }

    int fd = open(fifoPath, O_RDONLY);

    char fifoBuffer[100] = {};

    read(fd, fifoBuffer, sizeof(fifoBuffer));

    cout << "\nFIFO COMMUNICATION" << endl;
    cout << "Received: " << fifoBuffer << endl;

    close(fd);

    waitpid(pid, nullptr, 0);

    unlink(fifoPath);

    cout << "\nIPC testing completed successfully." << endl;

    return 0;
}

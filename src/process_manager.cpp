#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <vector>
#include <string>
#include <sstream>
#include <cerrno>
#include <csignal>
#include <sys/stat.h>
#include <fcntl.h>

using namespace std;

volatile sig_atomic_t parentInterrupted = 0;
volatile sig_atomic_t activeChildPid = -1;

void parentSigintHandler(int) {
    parentInterrupted = 1;

    if (activeChildPid > 0) {
        kill(static_cast<pid_t>(activeChildPid), SIGINT);
    }
}

bool writeAll(int fd, const string& data) {
    size_t total = 0;

    while (total < data.size()) {
        ssize_t n = write(fd, data.data() + total, data.size() - total);

        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }

        if (n == 0) return false;

        total += n;
    }

    return true;
}

int main() {
    struct sigaction sa{};
    sa.sa_handler = parentSigintHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, nullptr);

    signal(SIGPIPE, SIG_IGN);

    int pipefd[2];

    cout << "WAREHOUSE ROUTE PIPE MANAGER" << endl;

    if (pipe(pipefd) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        close(pipefd[0]);

        if (dup2(pipefd[1], 3) == -1) {
            perror("dup2");
            _exit(1);
        }

        close(pipefd[1]);

        execl("./build/route_planner",
              "route_planner",
              "--pipe",
              (char*)nullptr);

        perror("exec route_planner");
        _exit(1);
    }

    activeChildPid = pid;
    close(pipefd[1]);

    cout << "Parent created child: " << pid << endl;
    cout << "Route Planner started..." << endl;

    string received;
    char buffer[256];
    ssize_t bytes;

    while ((bytes = read(pipefd[0], buffer, sizeof(buffer))) > 0) {
        received.append(buffer, bytes);
    }

    close(pipefd[0]);

    if (bytes < 0 && errno == EINTR && parentInterrupted) {
        while (waitpid(pid, nullptr, 0) == -1 && errno == EINTR) {}
        cout << "Process Manager interrupted. Route Planner cleaned up." << endl;
        return 130;
    }

    if (bytes < 0) {
        perror("read");
        while (waitpid(pid, nullptr, 0) == -1 && errno == EINTR) {}
        return 1;
    }

    int status;

    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        activeChildPid = -1;
        return 1;
    }

    activeChildPid = -1;

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        cerr << "Route Planner failed." << endl;
        return 1;
    }

    istringstream input(received);
    int count;

    if (!(input >> count) || count <= 0 || count > 100) {
        cerr << "Invalid route data." << endl;
        return 1;
    }

    vector<pair<int,int>> route;

    for (int i = 0; i < count; i++) {
        int x, y;

        if (!(input >> x >> y) ||
            x < 0 || x >= 10 ||
            y < 0 || y >= 10) {
            cerr << "Invalid route cell." << endl;
            return 1;
        }

        route.push_back({x, y});
    }

    cout << "\nPIPE 1: Route received successfully!" << endl;
    cout << "Received cells: " << route.size() << endl;

    for (auto cell : route) {
        cout << "(" << cell.first << "," << cell.second << ") ";
    }
    cout << endl;

    // Create named FIFO for robot movement permissions.
    const char* fifoPath = "/tmp/memoona_traffic_fifo";
    unlink(fifoPath);

    if (mkfifo(fifoPath, 0666) == -1) {
        perror("mkfifo");
        return 1;
    }

    cout << "\\nNamed FIFO created: " << fifoPath << endl;

    // Second pipe: Process Manager -> Traffic Manager
    int trafficPipe[2];

    if (pipe(trafficPipe) == -1) {
        perror("traffic pipe");
        unlink(fifoPath);
        return 1;
    }

    pid_t trafficPid = fork();

    if (trafficPid > 0) {
        activeChildPid = trafficPid;

        // Ensure Traffic Manager has its own process group.
        if (setpgid(trafficPid, trafficPid) == -1 &&
            errno != EACCES && errno != ESRCH) {
            perror("setpgid parent");
        }

        cout << "Traffic Manager PID: " << trafficPid << endl;
    }

    if (trafficPid < 0) {
        perror("traffic fork");
        close(trafficPipe[0]);
        close(trafficPipe[1]);
        unlink(fifoPath);
        return 1;
    }

    if (trafficPid == 0) {
        // Traffic Manager becomes leader of its own process group.
        if (setpgid(0, 0) == -1) {
            perror("setpgid child");
            _exit(1);
        }

        close(trafficPipe[1]);

        if (dup2(trafficPipe[0], STDIN_FILENO) == -1) {
            perror("traffic dup2");
            _exit(1);
        }

        close(trafficPipe[0]);

        execl("./build/traffic_manager",
              "traffic_manager",
              (char*)nullptr);

        perror("exec traffic_manager");
        _exit(1);
    }

    close(trafficPipe[0]);

    string routeData = to_string(route.size()) + "\n";

    for (auto cell : route) {
        routeData += to_string(cell.first) + " ";
        routeData += to_string(cell.second) + "\n";
    }

    cout << "\nPIPE 2: Sending route to Traffic Manager..." << endl;

    bool sent = writeAll(trafficPipe[1], routeData);
    close(trafficPipe[1]);

    if (!sent) {
        cerr << "Failed to send route to Traffic Manager." << endl;
    } else {
        cout << "PIPE 2: Route sent successfully." << endl;
    }

    // Send startup permissions through named FIFO.
    int fifoFd = open(fifoPath, O_WRONLY);

    if (fifoFd == -1) {
        perror("FIFO open for writing");
        unlink(fifoPath);
        return 1;
    }

    string permissions =
        "PERMISSION|ROBOT1|MOVE\n"
        "PERMISSION|ROBOT2|MOVE\n";

    cout << "FIFO: Sending robot movement permissions..." << endl;

    bool permissionSent = writeAll(fifoFd, permissions);
    close(fifoFd);

    if (!permissionSent) {
        cerr << "FIFO permission sending failed." << endl;
    } else {
        cout << "FIFO: Both robot permissions sent." << endl;
    }

    if (!sent) {
        cerr << "Failed to send route to Traffic Manager." << endl;
    }

    int trafficStatus;

    pid_t waited;
    do {
        waited = waitpid(trafficPid, &trafficStatus, 0);
    } while (waited == -1 && errno == EINTR);

    if (waited == -1) {
        perror("traffic waitpid");
        unlink(fifoPath);
        return 1;
    }

    // Always remove the FIFO after Traffic Manager exits.
    unlink(fifoPath);
    activeChildPid = -1;

    if (parentInterrupted) {
        cout << "Process Manager interrupted. FIFO cleaned up." << endl;
        return 130;
    }

    if (!sent || !permissionSent || !WIFEXITED(trafficStatus) ||
        WEXITSTATUS(trafficStatus) != 0) {
        cerr << "Traffic Manager failed." << endl;
        return 1;
    }

    cout << "\nBoth pipe communications completed successfully." << endl;
    cout << "Parent process completed." << endl;

    return 0;
}

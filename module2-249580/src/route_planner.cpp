
#include <iostream>
#include <vector>
#include <queue>
#include <cmath>
#include <algorithm>
#include <tuple>
#include <string>
#include <unistd.h>
#include <cerrno>
#include <csignal>

using namespace std;

const int N = 10;

volatile sig_atomic_t planningInterrupted = 0;

void planningInterruptHandler(int) {
    planningInterrupted = 1;
}

int grid[N][N] = {
    {0,0,0,0,0,0,0,0,0,0},
    {0,1,1,0,0,0,1,1,0,0},
    {0,0,0,0,1,0,0,0,0,0},
    {1,1,0,0,1,0,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0},
    {0,1,1,1,0,1,1,0,1,0},
    {0,0,0,0,0,0,0,0,0,0},
    {0,1,1,0,1,1,0,1,1,0},
    {0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,1,0,0,0,0,0}
};

int dx[] = {-1, 1, 0, 0};
int dy[] = {0, 0, -1, 1};

bool valid(int x, int y) {
    return x >= 0 && x < N &&
           y >= 0 && y < N &&
           grid[x][y] == 0;
}

void displayGrid(const vector<pair<int,int>>& path) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            if (grid[i][j] == 1)
                cout << "# ";
            else if (find(path.begin(), path.end(),
                          make_pair(i,j)) != path.end())
                cout << "* ";
            else
                cout << ". ";
        }
        cout << endl;
    }
}

vector<pair<int,int>> bfs(int sx, int sy, int gx, int gy) {
    queue<pair<int,int>> q;

    vector<vector<bool>> visited(
        N, vector<bool>(N, false));

    vector<vector<pair<int,int>>> parent(
        N, vector<pair<int,int>>(N, {-1,-1}));

    q.push({sx,sy});
    visited[sx][sy] = true;

    while (!q.empty()) {
        auto current = q.front();
        q.pop();

        int x = current.first;
        int y = current.second;

        if (x == gx && y == gy)
            break;

        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d];
            int ny = y + dy[d];

            if (valid(nx,ny) && !visited[nx][ny]) {
                visited[nx][ny] = true;
                parent[nx][ny] = {x,y};
                q.push({nx,ny});
            }
        }
    }

    vector<pair<int,int>> path;

    if (!visited[gx][gy])
        return path;

    for (pair<int,int> p = {gx,gy};
         p.first != -1;
         p = parent[p.first][p.second]) {
        path.push_back(p);
    }

    reverse(path.begin(), path.end());
    return path;
}

vector<pair<int,int>> astar(int sx, int sy, int gx, int gy) {
    using Node = tuple<int,int,int,int>;

    priority_queue<Node, vector<Node>, greater<Node>> pq;

    vector<vector<int>> cost(
        N, vector<int>(N, 99999));

    vector<vector<pair<int,int>>> parent(
        N, vector<pair<int,int>>(N, {-1,-1}));

    cost[sx][sy] = 0;

    pq.push({
        abs(sx-gx) + abs(sy-gy),
        0, sx, sy
    });

    while (!pq.empty()) {
        auto [f,g,x,y] = pq.top();
        pq.pop();

        if (g != cost[x][y])
            continue;

        if (x == gx && y == gy)
            break;

        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d];
            int ny = y + dy[d];

            if (valid(nx,ny) && g + 1 < cost[nx][ny]) {
                cost[nx][ny] = g + 1;
                parent[nx][ny] = {x,y};

                int h = abs(nx-gx) + abs(ny-gy);

                pq.push({g+1+h, g+1, nx, ny});
            }
        }
    }

    vector<pair<int,int>> path;

    if (cost[gx][gy] == 99999)
        return path;

    for (pair<int,int> p = {gx,gy};
         p.first != -1;
         p = parent[p.first][p.second]) {
        path.push_back(p);
    }

    reverse(path.begin(), path.end());
    return path;
}

// Write complete route to the parent process
bool sendRouteThroughPipe(
    const vector<pair<int,int>>& path) {

    string message = to_string(path.size()) + "\n";

    for (auto p : path) {
        message += to_string(p.first) + " ";
        message += to_string(p.second) + "\n";
    }

    size_t total = 0;

    while (total < message.size()) {
        ssize_t written = write(
            3,
            message.data() + total,
            message.size() - total
        );

        if (written < 0) {
            if (errno == EINTR)
                continue;

            perror("Pipe write failed");
            return false;
        }

        if (written == 0)
            return false;

        total += static_cast<size_t>(written);
    }

    return true;
}

int main(int argc, char* argv[]) {

    struct sigaction interruptAction {};
    interruptAction.sa_handler = planningInterruptHandler;
    sigemptyset(&interruptAction.sa_mask);
    interruptAction.sa_flags = 0;

    if (sigaction(SIGINT, &interruptAction, nullptr) == -1) {
        perror("sigaction SIGINT");
        return 1;
    }
    int sx, sy, gx, gy, choice;

    cout << "WAREHOUSE ROBOT PATH PLANNER\n";

    cout << "Enter start row and column: ";
    if (!(cin >> sx >> sy)) {
        cerr << "Invalid start input.\n";
        return 1;
    }

    cout << "Enter goal row and column: ";
    if (!(cin >> gx >> gy)) {
        cerr << "Invalid goal input.\n";
        return 1;
    }

    if (!valid(sx,sy) || !valid(gx,gy)) {
        cerr << "Invalid start or goal position.\n";
        return 1;
    }

    cout << "\n1. BFS Algorithm\n";
    cout << "2. A* Algorithm\n";
    cout << "Select algorithm: ";

    if (!(cin >> choice)) {
        cerr << "Invalid algorithm input.\n";
        return 1;
    }

    // Protect the route-planning critical section from SIGINT.
    sigset_t planningSignals;
    sigemptyset(&planningSignals);
    sigaddset(&planningSignals, SIGINT);

    if (sigprocmask(SIG_BLOCK, &planningSignals, nullptr) == -1) {
        perror("sigprocmask block");
        return 1;
    }

    cout << "SIGINT blocked during route planning." << endl;

    vector<pair<int,int>> path;

    if (choice == 1)
        path = bfs(sx,sy,gx,gy);
    else if (choice == 2)
        path = astar(sx,sy,gx,gy);
    else {
        cerr << "Invalid choice.\n";
        sigprocmask(SIG_UNBLOCK, &planningSignals, nullptr);
        return 1;
    }

    // Deliver any pending SIGINT after planning finishes.
    if (sigprocmask(SIG_UNBLOCK, &planningSignals, nullptr) == -1) {
        perror("sigprocmask unblock");
        return 1;
    }

    cout << "SIGINT unblocked after route planning." << endl;

    if (planningInterrupted) {
        cerr << "Route planning interrupted by SIGINT." << endl;
        return 130;
    }

    if (path.empty()) {
        cerr << "No route available.\n";
        return 1;
    }

    cout << "\nRoute found:\n";

    for (auto p : path)
        cout << "(" << p.first << "," << p.second << ") ";

    cout << "\n\nTotal steps: " << path.size()-1 << "\n\n";

    displayGrid(path);

    // Pipe mode: send route instead of displaying it as the pipe payload.
    if (argc > 1 && string(argv[1]) == "--pipe") {
        if (!sendRouteThroughPipe(path))
            return 1;
    }

    return 0;
}

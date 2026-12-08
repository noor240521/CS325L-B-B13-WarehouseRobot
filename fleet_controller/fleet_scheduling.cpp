#include <iostream>
#include <fstream>
#include <cstdlib>
#include <vector>
#include <queue>
#include <algorithm>
using namespace std;

// One order: how long it takes and how urgent it is (1 = most urgent)
struct Order {
    int id;
    int time;
    int priority;
};

// Round Robin: every order gets a turn of 'quantum' time units
double roundRobin(vector<Order> orders, int quantum) {
    int n = orders.size();
    vector<int> remaining(n);
    vector<int> finish(n, 0);
    queue<int> waiting;

    for (int i = 0; i < n; i++) {
        remaining[i] = orders[i].time;
        waiting.push(i);
    }

    int clock = 0;
    while (!waiting.empty()) {
        int i = waiting.front();
        waiting.pop();

        int run = quantum;
        if (remaining[i] < quantum) run = remaining[i];

        clock = clock + run;
        remaining[i] = remaining[i] - run;

        if (remaining[i] > 0) waiting.push(i);   // not finished: go to the back
        else finish[i] = clock;                  // finished
    }

    // all orders arrive at time 0, so waiting time = finish time - work time
    double total = 0;
    for (int i = 0; i < n; i++) {
        total = total + (finish[i] - orders[i].time);
    }
    return total / n;
}

// helper for sorting: lower priority number goes first
bool moreUrgent(Order a, Order b) {
    if (a.priority != b.priority) return a.priority < b.priority;
    return a.id < b.id;
}

// Priority: most urgent orders are done first, one after another
double priorityScheduling(vector<Order> orders) {
    sort(orders.begin(), orders.end(), moreUrgent);

    int clock = 0;
    double total = 0;
    for (int i = 0; i < (int)orders.size(); i++) {
        total = total + clock;          // this order waited until 'clock'
        clock = clock + orders[i].time;
    }
    return total / orders.size();
}

int main() {
    srand(1);                           // same random numbers every run
    ofstream out("results.txt");
    out << "orders roundrobin priority" << endl;

    for (int n = 5; n <= 50; n = n + 5) {
        double rrTotal = 0;
        double prTotal = 0;

        // repeat 20 times with different random orders, then take the average
        for (int run = 0; run < 20; run++) {
            vector<Order> orders;
            for (int i = 0; i < n; i++) {
                Order o;
                o.id = i + 1;
                o.time = rand() % 10 + 1;       // 1 to 10 time units
                o.priority = rand() % 5 + 1;    // 1 to 5
                orders.push_back(o);
            }
            rrTotal = rrTotal + roundRobin(orders, 3);
            prTotal = prTotal + priorityScheduling(orders);
        }

        double rrAvg = rrTotal / 20;
        double prAvg = prTotal / 20;
        out << n << " " << rrAvg << " " << prAvg << endl;
        cout << n << " orders: Round Robin = " << rrAvg
             << ", Priority = " << prAvg << endl;
    }
    out.close();
    cout << "Saved results.txt" << endl;
    return 0;
}

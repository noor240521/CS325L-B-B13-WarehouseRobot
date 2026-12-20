#include <iostream>
#include <vector>
#include <chrono>
using namespace std;

const int R = 3;

struct Process {
    int allocation[R] = {1, 1, 1};
    int request[R] = {1, 1, 1};
    bool terminated = false;
};

int resolveDeadlock(int n)
{
    vector<Process> processes(n);
    int available[R] = {0, 0, 0};
    int victims = 0;

    while (true)
    {
        int work[R];
        for (int j = 0; j < R; j++)
            work[j] = available[j];

        vector<bool> finish(n, false);

        for (int i = 0; i < n; i++)
            finish[i] = processes[i].terminated;

        bool changed;

        do {
            changed = false;

            for (int i = 0; i < n; i++)
            {
                if (finish[i])
                    continue;

                bool possible = true;

                for (int j = 0; j < R; j++)
                    if (processes[i].request[j] > work[j])
                        possible = false;

                if (possible)
                {
                    for (int j = 0; j < R; j++)
                        work[j] += processes[i].allocation[j];

                    finish[i] = true;
                    changed = true;
                }
            }
        } while (changed);

        int victim = -1;

        for (int i = 0; i < n; i++)
        {
            if (!finish[i])
            {
                victim = i;
                break;
            }
        }

        if (victim == -1)
            break;

        // Recover by terminating one deadlocked process.
        processes[victim].terminated = true;

        for (int j = 0; j < R; j++)
            available[j] += processes[victim].allocation[j];

        victims++;
    }

    return victims;
}

int main()
{
    cout << "ROBOTS,AVERAGE_RESOLUTION_TIME_MS\n";

    const int repetitions = 10000;
    volatile int result = 0;

    for (int robots = 2; robots <= 10; robots += 2)
    {
        auto start = chrono::steady_clock::now();

        for (int i = 0; i < repetitions; i++)
            result += resolveDeadlock(robots);

        auto end = chrono::steady_clock::now();

        double totalMs =
            chrono::duration<double, milli>(end - start).count();

        cout << robots << ","
             << totalMs / repetitions << endl;
    }

    return result < 0;
}


#include <iostream>
#include <vector>
using namespace std;

const int P = 5;
const int R = 3;

int allocation[P][R] = {
    {0,1,0},
    {2,0,0},
    {3,0,2},
    {2,1,1},
    {0,0,2}
};

int maximum[P][R] = {
    {7,5,3},
    {3,2,2},
    {9,0,2},
    {2,2,2},
    {4,3,3}
};

int available[R] = {3,3,2};

void bankersAlgorithm() {
    int need[P][R];
    bool finish[P] = {};
    vector<int> sequence;

    for (int i = 0; i < P; i++)
        for (int j = 0; j < R; j++)
            need[i][j] = maximum[i][j] - allocation[i][j];

    int work[R];

    for (int j = 0; j < R; j++)
        work[j] = available[j];

    while (sequence.size() < P) {
        bool found = false;

        for (int i = 0; i < P; i++) {
            if (finish[i])
                continue;

            bool possible = true;

            for (int j = 0; j < R; j++) {
                if (need[i][j] > work[j])
                    possible = false;
            }

            if (possible) {
                for (int j = 0; j < R; j++)
                    work[j] += allocation[i][j];

                finish[i] = true;
                sequence.push_back(i);
                found = true;
            }
        }

        if (!found)
            break;
    }

    cout << "\nBANKER'S ALGORITHM\n";

    if (sequence.size() == P) {
        cout << "System is in SAFE state.\n";
        cout << "Safe sequence: ";

        for (int p : sequence)
            cout << "P" << p << " ";

        cout << endl;
    } else {
        cout << "System is in UNSAFE state.\n";
    }
}

void deadlockDetection() {
    int alloc[P][R] = {
        {0,1,0},
        {2,0,0},
        {3,0,3},
        {2,1,1},
        {0,0,2}
    };

    int request[P][R] = {
        {0,0,0},
        {2,0,2},
        {0,0,1},
        {1,0,0},
        {0,0,2}
    };

    int work[R] = {0,0,0};
    bool finish[P] = {};

    for (int i = 0; i < P; i++) {
        bool empty = true;

        for (int j = 0; j < R; j++) {
            if (alloc[i][j] != 0)
                empty = false;
        }

        finish[i] = empty;
    }

    bool changed;

    do {
        changed = false;

        for (int i = 0; i < P; i++) {
            if (finish[i])
                continue;

            bool possible = true;

            for (int j = 0; j < R; j++) {
                if (request[i][j] > work[j])
                    possible = false;
            }

            if (possible) {
                for (int j = 0; j < R; j++)
                    work[j] += alloc[i][j];

                finish[i] = true;
                changed = true;
            }
        }

    } while (changed);

    cout << "\nDEADLOCK DETECTION\n";

    bool deadlock = false;

    for (int i = 0; i < P; i++) {
        if (!finish[i]) {
            cout << "Deadlocked process: P" << i << endl;
            deadlock = true;
        }
    }

    if (!deadlock)
        cout << "No deadlock detected.\n";
}

int main() {
    cout << "WAREHOUSE RESOURCE MANAGEMENT\n";

    bankersAlgorithm();
    deadlockDetection();

    return 0;
}

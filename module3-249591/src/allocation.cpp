#include <iostream>
#include <vector>
#include <fstream>
#include <iomanip>
using namespace std;

struct Result {
    int stored;
    int used;
    int remaining;
    double utilization;
    double fragmentation;
};

Result firstFit(vector<int> shelves, vector<int> items) {
    int used = 0, stored = 0, total = 0;

    cout << "\n--- FIRST FIT ---\n";

    for (int item : items) {
        for (int i = 0; i < shelves.size(); i++) {
            if (shelves[i] >= item) {
                shelves[i] -= item;
                used += item;
                stored++;

                cout << "Item " << item
                     << " allocated to Shelf " << i + 1 << endl;
                break;
            }
        }
    }

    for (int s : shelves) total += s;

    int capacity = used + total;

    return {stored, used, total,
            used * 100.0 / capacity,
            total * 100.0 / capacity};
}

Result bestFit(vector<int> shelves, vector<int> items) {
    int used = 0, stored = 0, total = 0;

    cout << "\n--- BEST FIT ---\n";

    for (int item : items) {
        int best = -1;

        for (int i = 0; i < shelves.size(); i++) {
            if (shelves[i] >= item &&
                (best == -1 || shelves[i] < shelves[best])) {
                best = i;
            }
        }

        if (best != -1) {
            shelves[best] -= item;
            used += item;
            stored++;

            cout << "Item " << item
                 << " allocated to Shelf " << best + 1 << endl;
        }
    }

    for (int s : shelves) total += s;

    int capacity = used + total;

    return {stored, used, total,
            used * 100.0 / capacity,
            total * 100.0 / capacity};
}

int main() {
    vector<int> shelves = {30, 20, 40, 25};
    vector<int> items = {18, 15, 22, 12, 8};

    Result ff = firstFit(shelves, items);
    Result bf = bestFit(shelves, items);

    cout << fixed << setprecision(2);

    cout << "\n--- EXPERIMENT RESULTS ---\n";

    cout << "Algorithm\tStored\tUsed\tRemaining\tUtilization%\tFragmentation%\n";

    cout << "First-Fit\t" << ff.stored << "\t"
         << ff.used << "\t" << ff.remaining << "\t\t"
         << ff.utilization << "\t\t" << ff.fragmentation << endl;

    cout << "Best-Fit\t" << bf.stored << "\t"
         << bf.used << "\t" << bf.remaining << "\t\t"
         << bf.utilization << "\t\t" << bf.fragmentation << endl;

    ofstream file("output/experiment.csv");

    file << "Algorithm,Stored Items,Utilization,Fragmentation\n";
    file << "First-Fit," << ff.stored << ","
         << ff.utilization << "," << ff.fragmentation << "\n";
    file << "Best-Fit," << bf.stored << ","
         << bf.utilization << "," << bf.fragmentation << "\n";

    file.close();

    cout << "\nResults saved in output/experiment.csv\n";

    return 0;
}

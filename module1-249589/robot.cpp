#include <iostream>
#include <unistd.h>
using namespace std;

// A robot: prints 5 steps, one per second, then ends.
int main(int argc, char* argv[]) {
    for (int step = 1; step <= 5; step++) {
        cout << "Robot " << argv[1] << " step " << step << endl;
        sleep(1);
    }
    return 0;
}

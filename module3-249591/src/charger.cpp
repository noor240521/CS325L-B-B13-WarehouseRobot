
#include <iostream>
#include <unistd.h>
#include <string>
using namespace std;

int main(int argc, char* argv[]) {

    cout << "Arguments received: " << argc << endl;

    if (argc < 2) {
        cout << "Robot ID is missing!\n";
        return 1;
    }

    string robotID = argv[1];

    cout << "Robot ID: " << robotID << endl;

    cout << "Robot started charging...\n";

    for (int i = 0; i <= 100; i += 20) {

        cout << "Battery: " << i << "%\n";

        sleep(3);
    }

    cout << "Charging completed!\n";

    return 0;
}


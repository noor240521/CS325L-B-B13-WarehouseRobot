
#include <iostream>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <string>

using namespace std;

int main(int argc, char* argv[]) {

    const char* ordersFIFO = "/tmp/b13_orders";
    const char* chargeFIFO = "/tmp/b13_charge_req";

    mkfifo(ordersFIFO, 0666);
    mkfifo(chargeFIFO, 0666);

    if (argc < 2) {
        cout << "Usage: ./ipc order-send | order-receive | charge-send | charge-receive | low-battery-send\n";
        return 1;
    }

    string mode = argv[1];
    string message;
    const char* fifo;

    // Select FIFO and message
    if (mode == "order-send") {
        fifo = ordersFIFO;
        message = "ORDER|Laptop|A1";
    }
    else if (mode == "order-receive") {
        fifo = ordersFIFO;
    }
    else if (mode == "low-battery-send") {
        fifo = ordersFIFO;
        message = "LOW_BATTERY|101|20";
    }
    else if (mode == "charge-send") {
        fifo = chargeFIFO;
        message = "CHARGE_REQ|" + string(argc > 2 ? argv[2] : "101") + "\n";
    }
    else if (mode == "charge-receive") {
        fifo = chargeFIFO;
    }
    else {
        cout << "Invalid mode!\n";
        return 1;
    }

    // Send message
    if (mode == "order-send" ||
        mode == "charge-send" ||
        mode == "low-battery-send") {

        int fd = open(fifo, O_WRONLY);

        if (fd == -1) {
            perror("FIFO open failed");
            return 1;
        }

        write(fd, message.c_str(), message.length());
        close(fd);

        cout << "Message sent: " << message << endl;
    }

    // Receive message
    else {

        cout << "Waiting for message...\n";

        int fd = open(fifo, O_RDONLY);

        if (fd == -1) {
            perror("FIFO open failed");
            return 1;
        }

        char buffer[256] = {0};

        read(fd, buffer, sizeof(buffer) - 1);

        close(fd);

        cout << "Received: " << buffer << endl;
    }

    return 0;
}


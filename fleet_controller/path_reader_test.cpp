#include <iostream>
#include <unistd.h>
#include <fcntl.h>
using namespace std;

// Test program: pretends to be the Path & Traffic module.
// It reads path requests from the FIFO and prints them.
int main() {
    int fd = open("/tmp/b13_path_req", O_RDONLY);   // waits for the controller
    char buffer[100];
    int n;
    while ((n = read(fd, buffer, 99)) > 0) {
        buffer[n] = '\0';
        cout << "[Path module got] " << buffer;
    }
    close(fd);
    return 0;
}

#include <iostream>
#include <csignal>
#include <unistd.h>

using namespace std;

volatile sig_atomic_t interruptReceived = 0;

void handleInterrupt(int)
{
    interruptReceived = 1;
}

int main()
{
    struct sigaction action{};
    action.sa_handler = handleInterrupt;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;

    sigaction(SIGINT, &action, nullptr);

    sigset_t signalSet;
    sigemptyset(&signalSet);
    sigaddset(&signalSet, SIGINT);

    cout << "ROUTE PLANNING: Blocking SIGINT..." << endl;

    if (sigprocmask(SIG_BLOCK, &signalSet, nullptr) == -1)
    {
        perror("sigprocmask block");
        return 1;
    }

    cout << "SIGINT is blocked during planning." << endl;

    cout << "Generating a test SIGINT signal..." << endl;
    raise(SIGINT);

    sigset_t pendingSet;
    sigpending(&pendingSet);

    if (sigismember(&pendingSet, SIGINT))
        cout << "SIGINT is pending while planning." << endl;

    cout << "Route planning in progress..." << endl;
    sleep(2);

    cout << "Planning complete. Unblocking SIGINT..." << endl;

    if (sigprocmask(SIG_UNBLOCK, &signalSet, nullptr) == -1)
    {
        perror("sigprocmask unblock");
        return 1;
    }

    if (interruptReceived)
        cout << "Pending SIGINT received after unblocking." << endl;

    cout << "Signal masking test completed successfully." << endl;

    return 0;
}

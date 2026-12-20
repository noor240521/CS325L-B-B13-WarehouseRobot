#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <cstdlib>

using namespace std;

void robotProcess(int robot)
{
    setpgid(0, 0);

    while (true)
    {
        cout << "Robot " << robot << " is moving..." << endl;
        sleep(1);
    }
}

int main()
{
    cout << "WAREHOUSE PROCESS GROUP CONTROL" << endl;

    pid_t robot1 = fork();

    if (robot1 == 0)
        robotProcess(1);

    if (robot1 < 0)
    {
        perror("fork robot 1");
        return 1;
    }

    setpgid(robot1, robot1);

    pid_t robot2 = fork();

    if (robot2 == 0)
        robotProcess(2);

    if (robot2 < 0)
    {
        killpg(robot1, SIGTERM);
        waitpid(robot1, nullptr, 0);
        perror("fork robot 2");
        return 1;
    }

    setpgid(robot2, robot2);

    cout << "Robot 1 process group: " << robot1 << endl;
    cout << "Robot 2 process group: " << robot2 << endl;

    sleep(3);

    cout << "\nZONE STOP: Stopping Robot 1..." << endl;
    killpg(robot1, SIGSTOP);

    sleep(3);

    cout << "ZONE RESUME: Resuming Robot 1..." << endl;
    killpg(robot1, SIGCONT);

    sleep(3);

    cout << "\nEMERGENCY STOP: Stopping both robots..." << endl;
    killpg(robot1, SIGSTOP);
    killpg(robot2, SIGSTOP);

    sleep(3);

    cout << "EMERGENCY RESUME: Resuming both robots..." << endl;
    killpg(robot1, SIGCONT);
    killpg(robot2, SIGCONT);

    sleep(3);

    cout << "\nShutting down robot processes..." << endl;

    killpg(robot1, SIGTERM);
    killpg(robot2, SIGTERM);

    waitpid(robot1, nullptr, 0);
    waitpid(robot2, nullptr, 0);

    cout << "Both robot processes stopped successfully." << endl;

    return 0;
}

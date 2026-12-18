# B13 Warehouse Robot Coordinator
Operating Systems Lab (CS-325L), Air University, BSCSev-V-B

Group B13
- Member 1: Noor (249589), Fleet Controller, folder module1-249589
- Member 2: Memoona (249580), Path & Traffic, folder module2-249580
- Member 3: Amna (249591), Inventory & Charging, folder module3-249591

## Folders
- module1-249589, module2-249580, module3-249591: one module per member
- app: shared Qt main window (one tab per module)
- xv6: shared xv6-riscv source tree
- patches: member1.patch, member2.patch, member3.patch, combined.patch
- extra-feature: design document of Emergency Stop and Zone Stop
- graphs: experiment data and graph images
- report: final report PDF

## Requirements (Ubuntu)
sudo apt install build-essential git cmake qtbase5-dev gnuplot qemu-system-riscv gcc-riscv64-linux-gnu

## Module 1: Fleet Controller
cd module1-249589
g++ robot.cpp -o robot
g++ fleet_controller.cpp -o fleet_controller -pthread
./fleet_controller

While it runs, type a command and press Enter:
ESTOP, RESUME, ZSTOP A, ZRESUME A, ZSTOP B, ZRESUME B
Ctrl+C shuts everything down cleanly.

Test programs of Module 1:
- g++ fleet_threads.cpp -o fleet_threads -pthread    (threads, semaphore, mutex)
- g++ fleet_signals.cpp -o fleet_signals             (SIGCHLD and SIGINT)
- g++ fleet_scheduling.cpp -o fleet_scheduling && ./fleet_scheduling && gnuplot plot.gp
  (Round Robin vs Priority, graph in graph.png)
- g++ path_reader_test.cpp -o path_reader_test       (reads the FIFO; run it in a second terminal)

## Qt window
Build Module 1 first, then:
cd app
qmake
make
./b13_gui

## xv6 (RISC-V)
cd xv6
make qemu CPUS=1
At the xv6 prompt run: prio_test
Leave QEMU with Ctrl+A, then X.
Patches: patches/member1.patch (Noor), patches/combined.patch (all members).
Apply on a clean xv6: git am patches/member1.patch

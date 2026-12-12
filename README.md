# B13 Warehouse Robot Coordinator
Operating Systems Lab (CS-325L), Air University

Members:
- Noor (249589): Module 1, Fleet Controller
- Memoona (249580): Module 2, Path & Traffic
- Amna (249591): Module 3, Inventory & Charging

## Build and run Module 1
cd module1-249589
g++ robot.cpp -o robot
g++ fleet_controller.cpp -o fleet_controller -pthread
./fleet_controller

## Qt window
cd app
qmake
make
./b13_gui# B13 Warehouse Robot Coordinator

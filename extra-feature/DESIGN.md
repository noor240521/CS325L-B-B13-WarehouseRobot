# Extra Feature: Emergency Stop and Zone Stop
Group B13: Noor (249589), Memoona (249580), Amna (249591)
Status: draft, to be agreed by all three members

## 1. What it does
- E-Stop freezes every robot at once. Resume continues from the same step.
- Zone Stop freezes only the robots of one zone. Other zones keep working.
- The Qt window has buttons for both and shows which zones are stopped.

## 2. New mechanisms (not used in the modules)
- Process groups: setpgid(), killpg()
- Job control signals: SIGSTOP and SIGCONT
- Signal sets: sigemptyset(), sigaddset(), sigprocmask()

## 3. Design
- The warehouse has two zones, A and B. Each zone has one process group.
- A robot's zone comes from the shelf slot of its order (A.. = zone A, B.. = zone B).
- Fleet Controller forks the robot. The first robot of a zone becomes group leader with setpgid(0, 0). The next robots join it with setpgid(0, leaderPid). The parent calls setpgid for the same child too, to avoid a race.
- A robot stays in its zone group until it finishes (the zone does not change while it runs).
- Robots never share a group with the controller or the GUI, so a stop cannot freeze the application.
- E-Stop: killpg(zone, SIGSTOP) for every zone. Resume: killpg(zone, SIGCONT) for every zone.
- Zone Stop X and Zone Resume X: the same, for one zone only.
- The GUI sends one-line commands to the Fleet Controller through a pipe: ESTOP, RESUME, ZSTOP A, ZRESUME A.
- Fleet Controller passes the command to the other modules through the existing FIFOs, so each module freezes its own part.
- On shutdown (SIGINT) the controller sends SIGCONT first and then SIGTERM. A stopped process cannot act on SIGTERM until it is continued.

## 4. Who builds what
- Noor (Member 1): zone groups with setpgid, E-Stop / Resume / Zone Stop with killpg, command pipe from the GUI, shutdown with SIGCONT then SIGTERM, buttons in the Fleet tab.
- Memoona (Member 2): zone map (cell to zone), marks the cells of a stopped zone as blocked and unblocks them on resume, blocks SIGALRM with sigprocmask while the reservation table changes, shows stopped zones in the Map tab.
- Amna (Member 3): puts charger processes in their own group and freezes / resumes them on ESTOP / RESUME so battery levels stop changing, logs the time of every finished order, runs the experiment and draws the graph, shows paused charging in the Inventory tab.
- All three: can explain the whole feature in the viva.

## 5. Experiment
- Same run of 60 s with 2, 4, 6 and 8 robots.
- At second 20 the system is stopped for 10 s: once with E-Stop (all zones), once with Zone Stop (zone A only).
- Measured: orders finished per minute.
- Graph: x = number of robots, y = orders per minute, one line for each case.
- Expected: Zone Stop loses less work than E-Stop.

## 6. Tests
- E-Stop then Resume: robots continue from the same step.
- Zone Stop A: robots of zone B keep running.
- SIGINT while stopped: all processes exit, no zombies, FIFOs removed.
- Unseen test: the instructor picks a robot or a zone, we stop and resume it during the run.

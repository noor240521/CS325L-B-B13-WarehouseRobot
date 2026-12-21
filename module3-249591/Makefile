
CXX = g++
CXXFLAGS = -std=c++17 -pthread -Iinclude

all: inventory charger charge_manager signals threads charging_timer sync ipc allocation

inventory:
	$(CXX) $(CXXFLAGS) src/main.cpp src/inventory.cpp -o output/inventory

charger:
	$(CXX) $(CXXFLAGS) src/charger.cpp -o output/charger

charge_manager:
	$(CXX) $(CXXFLAGS) src/charge_manager.cpp -o output/charge_manager

signals:
	$(CXX) $(CXXFLAGS) src/signals.cpp -o output/signals

threads:
	$(CXX) $(CXXFLAGS) src/threads.cpp -o output/threads

sync:
	$(CXX) $(CXXFLAGS) src/sync.cpp -o output/sync

ipc:
	$(CXX) $(CXXFLAGS) src/ipc.cpp -o output/ipc

allocation:
	$(CXX) $(CXXFLAGS) src/allocation.cpp -o output/allocation

clean:
	rm -f output/*

charging_timer:
	$(CXX) $(CXXFLAGS) src/charging_timer.cpp -o output/charging_timer

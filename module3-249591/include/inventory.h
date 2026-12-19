
#ifndef INVENTORY_H
#define INVENTORY_H

#include <iostream>
#include <string>
#include <vector>
#include <mutex>

using namespace std;

struct Item {
    int id;
    string name;
    int quantity;
    string shelf;
};

class Inventory {
private:
    vector<Item> items;
    mutex stockMutex;

public:
    Inventory();

    void displayStock();
    void addItem(int id, string name, int quantity, string shelf);
    void updateStock(int id, int amount);

    vector<Item> getItems();
};

#endif


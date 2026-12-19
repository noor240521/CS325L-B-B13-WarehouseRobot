
#include "inventory.h"

Inventory::Inventory() {
    items.push_back({1, "Laptop", 10, "A1"});
    items.push_back({2, "Mouse", 20, "A2"});
    items.push_back({3, "Keyboard", 15, "A3"});
}

void Inventory::displayStock() {
    lock_guard<mutex> lock(stockMutex);

    cout << "\n--- INVENTORY ---\n";

    for (const auto &item : items) {
        cout << item.id << " "
             << item.name << " "
             << item.quantity << " "
             << item.shelf << endl;
    }
}

void Inventory::addItem(int id, string name,
                        int quantity, string shelf) {
    lock_guard<mutex> lock(stockMutex);

    for (auto &item : items) {
        if (item.id == id) {
            item.quantity += quantity;
            cout << "Stock updated!\n";
            return;
        }
    }

    items.push_back({id, name, quantity, shelf});
    cout << "New item added!\n";
}

void Inventory::updateStock(int id, int amount) {
    lock_guard<mutex> lock(stockMutex);

    for (auto &item : items) {
        if (item.id == id) {
            if (amount > 0 && item.quantity >= amount) {
                item.quantity -= amount;
                cout << "Order completed!\n";
                cout << "Remaining: " << item.quantity << endl;
            } else {
                cout << "Not enough stock!\n";
            }
            return;
        }
    }

    cout << "Item not found!\n";
}

vector<Item> Inventory::getItems() {
    lock_guard<mutex> lock(stockMutex);
    return items;
}


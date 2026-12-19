#include "inventory.h"

int main() {
    Inventory warehouse;

    int choice, id, quantity;
    string name, shelf;

    do {
        cout << "\n===== WAREHOUSE INVENTORY =====\n";
        cout << "1. Display Stock\n";
        cout << "2. Add Stock\n";
        cout << "3. Process Order\n";
        cout << "4. Exit\n";

        cout << "Enter choice: ";
        cin >> choice;

        switch (choice) {
        case 1:
            warehouse.displayStock();
            break;

        case 2:
            cout << "Item ID: ";
            cin >> id;

            cout << "Item Name: ";
            cin >> name;

            cout << "Quantity: ";
            cin >> quantity;

            cout << "Shelf: ";
            cin >> shelf;

            warehouse.addItem(id, name, quantity, shelf);
            break;

        case 3:
            cout << "Item ID: ";
            cin >> id;

            cout << "Quantity: ";
            cin >> quantity;

            warehouse.updateStock(id, quantity);
            break;

        case 4:
            cout << "System closed.\n";
            break;

        default:
            cout << "Invalid choice!\n";
        }

    } while (choice != 4);

    return 0;
}

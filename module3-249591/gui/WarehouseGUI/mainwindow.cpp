
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "inventory.h"

#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QInputDialog>
#include <QMessageBox>

InventoryWindow::InventoryWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowTitle("B13 Warehouse - Inventory Manager");
    resize(800, 500);

    Inventory *inventory = new Inventory();

    QTabWidget *tabs = new QTabWidget(this);

    QWidget *inventoryTab = new QWidget();
    QVBoxLayout *inventoryLayout = new QVBoxLayout(inventoryTab);

    QLabel *title = new QLabel("Warehouse Stock");

    QTableWidget *stockTable = new QTableWidget(0, 4);
    stockTable->setHorizontalHeaderLabels(
        {"ID", "Product", "Quantity", "Shelf"}
        );

    stockTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    auto refreshTable = [=]() {
        vector<Item> items = inventory->getItems();

        stockTable->setRowCount(0);

        for (const auto &item : items) {
            int row = stockTable->rowCount();
            stockTable->insertRow(row);

            stockTable->setItem(row, 0, new QTableWidgetItem(QString::number(item.id)));
            stockTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(item.name)));
            stockTable->setItem(row, 2, new QTableWidgetItem(QString::number(item.quantity)));
            stockTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(item.shelf)));
        }
    };

    QPushButton *addButton = new QPushButton("Add Stock");
    QPushButton *orderButton = new QPushButton("Process Order");

    inventoryLayout->addWidget(title);
    inventoryLayout->addWidget(stockTable);
    inventoryLayout->addWidget(addButton);
    inventoryLayout->addWidget(orderButton);

    connect(addButton, &QPushButton::clicked, this, [=]() {
        bool ok;

        QString name = QInputDialog::getText(
            this, "Add Stock", "Product name:", QLineEdit::Normal, "", &ok
            );

        if (!ok || name.trimmed().isEmpty())
            return;

        int quantity = QInputDialog::getInt(
            this, "Add Stock", "Quantity:", 1, 1, 10000, 1, &ok
            );

        if (!ok)
            return;

        int id = QInputDialog::getInt(
            this, "Add Stock", "Product ID:", 4, 1, 10000, 1, &ok
            );

        if (!ok)
            return;

        QString shelf = QInputDialog::getText(
            this, "Add Stock", "Shelf:", QLineEdit::Normal, "New", &ok
            );

        if (!ok || shelf.trimmed().isEmpty())
            return;

        inventory->addItem(
            id, name.toStdString(), quantity, shelf.toStdString()
            );

        refreshTable();
    });

    connect(orderButton, &QPushButton::clicked, this, [=]() {
        int row = stockTable->currentRow();

        if (row < 0) {
            QMessageBox::warning(this, "Warning", "Select a product first.");
            return;
        }

        int id = stockTable->item(row, 0)->text().toInt();

        bool ok;
        int quantity = QInputDialog::getInt(
            this, "Process Order", "Order quantity:", 1, 1, 10000, 1, &ok
            );

        if (!ok)
            return;

        int available = stockTable->item(row, 2)->text().toInt();

        if (quantity > available) {
            QMessageBox::warning(this, "Error", "Not enough stock!");
            return;
        }

        inventory->updateStock(id, quantity);
        refreshTable();

        QMessageBox::information(this, "Success", "Order processed!");
    });

    refreshTable();

    QWidget *batteryTab = new QWidget();
    QVBoxLayout *batteryLayout = new QVBoxLayout(batteryTab);
    batteryLayout->addWidget(new QLabel("Robot 101: 80%"));
    batteryLayout->addWidget(new QLabel("Robot 102: 65%"));

    QWidget *chargingTab = new QWidget();
    QVBoxLayout *chargingLayout = new QVBoxLayout(chargingTab);
    chargingLayout->addWidget(new QLabel("Bay 1: Available"));
    chargingLayout->addWidget(new QLabel("Bay 2: Occupied"));

    tabs->addTab(inventoryTab, "Inventory");
    tabs->addTab(batteryTab, "Battery");
    tabs->addTab(chargingTab, "Charging Bays");

    setCentralWidget(tabs);
}

InventoryWindow::~InventoryWindow()
{
    delete ui;
}



QWidget *createInventoryTab(QWidget *parent)
{
    return new InventoryWindow(parent);
}

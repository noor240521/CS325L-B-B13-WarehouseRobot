#ifndef B13_INVENTORY_PAGE_H
#define B13_INVENTORY_PAGE_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QTableWidget;
class InventoryService;

class InventoryPage : public QWidget {
    Q_OBJECT
public:
    explicit InventoryPage(InventoryService *inventory, QWidget *parent = nullptr);

private:
    void refresh();
    void openAddDialog();
    void openOrderDialog();

    InventoryService *m_inventory;
    QLabel *m_kpiSkus;
    QLabel *m_kpiUnits;
    QLabel *m_kpiLowStock;
    QLineEdit *m_searchEdit;
    QTableWidget *m_table;
    QLabel *m_feedback;
};

#endif // B13_INVENTORY_PAGE_H

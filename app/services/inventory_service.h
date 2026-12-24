#ifndef B13_INVENTORY_SERVICE_H
#define B13_INVENTORY_SERVICE_H

#include <QObject>
#include <QString>
#include <QVector>
#include "inventory.h"

class LogService;

struct InventoryItemView {
    int id;
    QString name;
    int quantity;
    QString shelf;
};

class InventoryService : public QObject {
    Q_OBJECT
public:
    explicit InventoryService(LogService *logger, QObject *parent = nullptr);

    QVector<InventoryItemView> items() const;
    int skuCount() const;
    int totalUnits() const;
    int lowStockCount(int threshold = 10) const;

    bool addOrRestockItem(int id, const QString &name, int quantity,
                          const QString &shelf, QString *outMessage = nullptr);
    bool processOrder(int id, int quantity, QString *outMessage = nullptr);

signals:
    void inventoryChanged();

private:
    mutable Inventory m_inventory; // Preserves original module3 Inventory class + mutex
    LogService *m_logger;
};

#endif // B13_INVENTORY_SERVICE_H

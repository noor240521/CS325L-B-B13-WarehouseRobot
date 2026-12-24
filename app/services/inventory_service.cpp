#include "inventory_service.h"
#include "log_service.h"

InventoryService::InventoryService(LogService *logger, QObject *parent)
    : QObject(parent), m_logger(logger) {
    if (m_logger) {
        m_logger->info("Inventory", "Loaded initial warehouse inventory ("
            + QString::number(skuCount()) + " SKUs, "
            + QString::number(totalUnits()) + " units).");
    }
}

QVector<InventoryItemView> InventoryService::items() const {
    QVector<InventoryItemView> result;
    const auto raw = m_inventory.getItems();
    result.reserve(static_cast<int>(raw.size()));
    for (const auto &it : raw) {
        result.push_back({
            it.id,
            QString::fromStdString(it.name),
            it.quantity,
            QString::fromStdString(it.shelf)
        });
    }
    return result;
}

int InventoryService::skuCount() const {
    return static_cast<int>(m_inventory.getItems().size());
}

int InventoryService::totalUnits() const {
    int sum = 0;
    for (const auto &it : m_inventory.getItems()) sum += it.quantity;
    return sum;
}

int InventoryService::lowStockCount(int threshold) const {
    int count = 0;
    for (const auto &it : m_inventory.getItems()) {
        if (it.quantity <= threshold) count++;
    }
    return count;
}

bool InventoryService::addOrRestockItem(int id, const QString &name, int quantity,
                                        const QString &shelf, QString *outMessage) {
    if (id <= 0) {
        if (outMessage) *outMessage = "Product ID must be a positive integer.";
        return false;
    }
    if (quantity <= 0) {
        if (outMessage) *outMessage = "Quantity must be greater than zero.";
        return false;
    }
    const QString cleanName = name.trimmed();
    const QString cleanShelf = shelf.trimmed();
    if (cleanName.isEmpty()) {
        if (outMessage) *outMessage = "Product name cannot be empty.";
        return false;
    }
    if (cleanShelf.isEmpty()) {
        if (outMessage) *outMessage = "Shelf location cannot be empty.";
        return false;
    }

    bool existed = false;
    QString existingName;
    for (const auto &it : m_inventory.getItems()) {
        if (it.id == id) {
            existed = true;
            existingName = QString::fromStdString(it.name);
            break;
        }
    }

    m_inventory.addItem(id, cleanName.toStdString(), quantity, cleanShelf.toStdString());

    const QString msg = existed
        ? QString("Restocked #%1 (%2) by +%3 units.").arg(id).arg(existingName).arg(quantity)
        : QString("Added new SKU #%1 (%2) — %3 units at shelf %4.")
              .arg(id).arg(cleanName).arg(quantity).arg(cleanShelf);

    if (outMessage) *outMessage = msg;
    if (m_logger) m_logger->success("Inventory", msg);
    emit inventoryChanged();
    return true;
}

bool InventoryService::processOrder(int id, int quantity, QString *outMessage) {
    if (quantity <= 0) {
        if (outMessage) *outMessage = "Order quantity must be greater than zero.";
        return false;
    }

    bool found = false;
    int available = 0;
    QString itemName;
    for (const auto &it : m_inventory.getItems()) {
        if (it.id == id) {
            found = true;
            available = it.quantity;
            itemName = QString::fromStdString(it.name);
            break;
        }
    }

    if (!found) {
        const QString msg = QString("Product ID #%1 not found in inventory.").arg(id);
        if (outMessage) *outMessage = msg;
        if (m_logger) m_logger->error("Inventory", msg);
        return false;
    }

    if (quantity > available) {
        const QString msg = QString("Insufficient stock for %1 (#%2): requested %3, available %4.")
                                .arg(itemName).arg(id).arg(quantity).arg(available);
        if (outMessage) *outMessage = msg;
        if (m_logger) m_logger->warn("Inventory", msg);
        return false;
    }

    m_inventory.updateStock(id, quantity);
    const QString msg = QString("Order fulfilled: %1 x %2 (#%3). Remaining: %4.")
                            .arg(quantity).arg(itemName).arg(id).arg(available - quantity);
    if (outMessage) *outMessage = msg;
    if (m_logger) m_logger->success("Inventory", msg);
    emit inventoryChanged();
    return true;
}

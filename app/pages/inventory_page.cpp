#include "inventory_page.h"
#include "../services/inventory_service.h"
#include "../widgets/ui_helpers.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>

InventoryPage::InventoryPage(InventoryService *inventory, QWidget *parent)
    : QWidget(parent), m_inventory(inventory) {
    setObjectName("pageRoot");

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // Header
    QHBoxLayout *header = new QHBoxLayout();
    QVBoxLayout *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    titleCol->addWidget(UiHelpers::createPageTitle("Inventory Management", this));
    titleCol->addWidget(UiHelpers::createPageSubtitle(
        "Module 3 (249591) — Mutex-synchronized warehouse stock catalog, restocking & order fulfillment.", this));
    header->addLayout(titleCol);
    header->addStretch();
    header->addWidget(UiHelpers::createBadge("Mutex Protected", "#064E3B", "#6EE7B7", "#059669", this));
    root->addLayout(header);

    // KPI Row
    QHBoxLayout *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(12);
    auto cs = UiHelpers::createKpiCard("TOTAL SKUS", "0", "Unique products tracked", "#38BDF8", this);
    auto cu = UiHelpers::createKpiCard("TOTAL UNITS", "0", "Combined stock quantity", "#34D399", this);
    auto cl = UiHelpers::createKpiCard("LOW STOCK ALERTS", "0", "Items with quantity <= 10", "#FBBF24", this);
    m_kpiSkus = cs.valueLabel;
    m_kpiUnits = cu.valueLabel;
    m_kpiLowStock = cl.valueLabel;
    kpiRow->addWidget(cs.frame);
    kpiRow->addWidget(cu.frame);
    kpiRow->addWidget(cl.frame);
    root->addLayout(kpiRow);

    // Toolbar + Table Card
    QFrame *tableCard = UiHelpers::createCard("card", this);
    QVBoxLayout *tl = new QVBoxLayout(tableCard);
    tl->setContentsMargins(18, 16, 18, 16);
    tl->setSpacing(12);

    QHBoxLayout *toolbar = new QHBoxLayout();
    toolbar->setSpacing(10);
    m_searchEdit = new QLineEdit(tableCard);
    m_searchEdit->setPlaceholderText("Search by product ID, name, or shelf...");
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMaximumWidth(360);

    QPushButton *btnAdd = new QPushButton("+ Add / Restock", tableCard);
    btnAdd->setObjectName("btnSuccess");
    btnAdd->setCursor(Qt::PointingHandCursor);

    QPushButton *btnOrder = new QPushButton("Process Order", tableCard);
    btnOrder->setObjectName("btnPrimary");
    btnOrder->setCursor(Qt::PointingHandCursor);

    toolbar->addWidget(m_searchEdit, 1);
    toolbar->addStretch();
    toolbar->addWidget(btnAdd);
    toolbar->addWidget(btnOrder);
    tl->addLayout(toolbar);

    m_table = new QTableWidget(0, 5, tableCard);
    m_table->setHorizontalHeaderLabels({"Product ID", "Product Name", "Quantity", "Shelf Location", "Stock Status"});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(40);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    tl->addWidget(m_table, 1);

    m_feedback = new QLabel("Select a product row to process an order, or click '+ Add / Restock' to update stock.", tableCard);
    m_feedback->setStyleSheet("color: #94A3B8; font-size: 12px;");
    tl->addWidget(m_feedback);

    root->addWidget(tableCard, 1);

    connect(m_searchEdit, &QLineEdit::textChanged, this, &InventoryPage::refresh);
    connect(btnAdd, &QPushButton::clicked, this, &InventoryPage::openAddDialog);
    connect(btnOrder, &QPushButton::clicked, this, &InventoryPage::openOrderDialog);
    connect(m_inventory, &InventoryService::inventoryChanged, this, &InventoryPage::refresh);

    refresh();
}

void InventoryPage::refresh() {
    m_kpiSkus->setText(QString::number(m_inventory->skuCount()));
    m_kpiUnits->setText(QString::number(m_inventory->totalUnits()));
    m_kpiLowStock->setText(QString::number(m_inventory->lowStockCount()));

    const QString filter = m_searchEdit->text().trimmed().toLower();
    const auto items = m_inventory->items();

    m_table->setRowCount(0);
    for (const auto &it : items) {
        if (!filter.isEmpty()) {
            const bool match = QString::number(it.id).contains(filter)
                            || it.name.toLower().contains(filter)
                            || it.shelf.toLower().contains(filter);
            if (!match) continue;
        }

        const int row = m_table->rowCount();
        m_table->insertRow(row);

        auto *idItem = new QTableWidgetItem(QString::number(it.id));
        idItem->setData(Qt::UserRole, it.id);
        idItem->setTextAlignment(Qt::AlignCenter);

        auto *nameItem = new QTableWidgetItem(it.name);
        auto *qtyItem = new QTableWidgetItem(QString::number(it.quantity));
        qtyItem->setTextAlignment(Qt::AlignCenter);

        auto *shelfItem = new QTableWidgetItem(it.shelf);
        shelfItem->setTextAlignment(Qt::AlignCenter);

        QString statusText = "In Stock";
        QColor statusColor("#34D399");
        if (it.quantity == 0) {
            statusText = "Out of Stock";
            statusColor = QColor("#F87171");
        } else if (it.quantity <= 10) {
            statusText = "Low Stock";
            statusColor = QColor("#FBBF24");
        }
        auto *statusItem = new QTableWidgetItem(statusText);
        statusItem->setForeground(statusColor);
        statusItem->setTextAlignment(Qt::AlignCenter);
        QFont f = statusItem->font();
        f.setBold(true);
        statusItem->setFont(f);

        m_table->setItem(row, 0, idItem);
        m_table->setItem(row, 1, nameItem);
        m_table->setItem(row, 2, qtyItem);
        m_table->setItem(row, 3, shelfItem);
        m_table->setItem(row, 4, statusItem);
    }
}

void InventoryPage::openAddDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle("Add or Restock Product");
    dlg.setMinimumWidth(380);

    QFormLayout *form = new QFormLayout(&dlg);
    form->setContentsMargins(20, 18, 20, 18);
    form->setSpacing(12);

    int nextId = 1;
    for (const auto &it : m_inventory->items()) {
        if (it.id >= nextId) nextId = it.id + 1;
    }

    auto *idSpin = new QSpinBox(&dlg);
    idSpin->setRange(1, 100000);
    idSpin->setValue(nextId);

    auto *nameEdit = new QLineEdit(&dlg);
    nameEdit->setPlaceholderText("e.g. Barcode Scanner");

    auto *qtySpin = new QSpinBox(&dlg);
    qtySpin->setRange(1, 100000);
    qtySpin->setValue(10);

    auto *shelfEdit = new QLineEdit(&dlg);
    shelfEdit->setText("A4");

    form->addRow("Product ID:", idSpin);
    form->addRow("Product Name:", nameEdit);
    form->addRow("Quantity:", qtySpin);
    form->addRow("Shelf Location:", shelfEdit);

    auto *note = new QLabel("Using an existing Product ID adds quantity to that SKU.", &dlg);
    note->setStyleSheet("color: #64748B; font-size: 11px;");
    note->setWordWrap(true);
    form->addRow(note);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted) return;

    QString msg;
    bool ok = m_inventory->addOrRestockItem(
        idSpin->value(), nameEdit->text(), qtySpin->value(), shelfEdit->text(), &msg);
    if (!ok) {
        QMessageBox::warning(this, "Validation Error", msg);
        m_feedback->setText(msg);
        m_feedback->setStyleSheet("color: #F87171; font-size: 12px;");
        return;
    }
    m_feedback->setText(msg);
    m_feedback->setStyleSheet("color: #34D399; font-size: 12px;");
}

void InventoryPage::openOrderDialog() {
    const int row = m_table->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Select Product", "Please select a product row from the table first.");
        return;
    }

    const int id = m_table->item(row, 0)->data(Qt::UserRole).toInt();
    const QString name = m_table->item(row, 1)->text();
    const int available = m_table->item(row, 2)->text().toInt();

    QDialog dlg(this);
    dlg.setWindowTitle("Process Stock Order");
    dlg.setMinimumWidth(360);

    QFormLayout *form = new QFormLayout(&dlg);
    form->setContentsMargins(20, 18, 20, 18);
    form->setSpacing(12);

    form->addRow("Product:", new QLabel(QString("#%1 — %2").arg(id).arg(name), &dlg));
    form->addRow("Available Stock:", new QLabel(QString::number(available), &dlg));

    auto *qtySpin = new QSpinBox(&dlg);
    qtySpin->setRange(1, qMax(1, available));
    qtySpin->setValue(1);
    form->addRow("Order Quantity:", qtySpin);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted) return;

    QString msg;
    bool ok = m_inventory->processOrder(id, qtySpin->value(), &msg);
    if (!ok) {
        QMessageBox::warning(this, "Order Failed", msg);
        m_feedback->setText(msg);
        m_feedback->setStyleSheet("color: #F87171; font-size: 12px;");
        return;
    }
    m_feedback->setText(msg);
    m_feedback->setStyleSheet("color: #34D399; font-size: 12px;");
    QMessageBox::information(this, "Order Processed", msg);
}

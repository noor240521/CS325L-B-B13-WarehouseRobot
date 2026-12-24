#include "logs_page.h"
#include "../services/log_service.h"
#include "../widgets/ui_helpers.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>

LogsPage::LogsPage(LogService *logger, QWidget *parent)
    : QWidget(parent), m_logger(logger) {
    setObjectName("pageRoot");

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    QVBoxLayout *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    titleCol->addWidget(UiHelpers::createPageTitle("System Activity & Logs", this));
    titleCol->addWidget(UiHelpers::createPageSubtitle(
        "Unified chronological audit stream across all modules and backend processes.", this));
    root->addLayout(titleCol);

    QFrame *card = UiHelpers::createCard("card", this);
    QVBoxLayout *cl = new QVBoxLayout(card);
    cl->setContentsMargins(18, 16, 18, 16);
    cl->setSpacing(12);

    QHBoxLayout *toolbar = new QHBoxLayout();
    toolbar->setSpacing(10);

    m_moduleFilter = new QComboBox(card);
    m_moduleFilter->addItems({"All Modules", "System", "Fleet", "Path & Traffic", "Inventory", "Charging"});

    m_levelFilter = new QComboBox(card);
    m_levelFilter->addItems({"All Levels", "INFO", "SUCCESS", "WARN", "ERROR"});

    m_searchEdit = new QLineEdit(card);
    m_searchEdit->setPlaceholderText("Filter log messages...");
    m_searchEdit->setClearButtonEnabled(true);

    QPushButton *btnClear = new QPushButton("Clear Logs", card);
    btnClear->setCursor(Qt::PointingHandCursor);

    toolbar->addWidget(m_moduleFilter);
    toolbar->addWidget(m_levelFilter);
    toolbar->addWidget(m_searchEdit, 1);
    toolbar->addWidget(btnClear);
    cl->addLayout(toolbar);

    m_table = new QTableWidget(0, 4, card);
    m_table->setHorizontalHeaderLabels({"Timestamp", "Module", "Level", "Message"});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setAlternatingRowColors(true);
    cl->addWidget(m_table, 1);

    root->addWidget(card, 1);

    connect(m_moduleFilter, &QComboBox::currentTextChanged, this, &LogsPage::rebuildTable);
    connect(m_levelFilter, &QComboBox::currentTextChanged, this, &LogsPage::rebuildTable);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &LogsPage::rebuildTable);
    connect(btnClear, &QPushButton::clicked, m_logger, &LogService::clear);
    connect(m_logger, &LogService::entryAdded, this, &LogsPage::rebuildTable);
    connect(m_logger, &LogService::cleared, this, &LogsPage::rebuildTable);

    rebuildTable();
}

void LogsPage::rebuildTable() {
    const QString modF = m_moduleFilter->currentText();
    const QString lvlF = m_levelFilter->currentText();
    const QString txtF = m_searchEdit->text().trimmed().toLower();

    const auto &entries = m_logger->entries();
    m_table->setRowCount(0);

    for (int i = entries.size() - 1; i >= 0; i--) {
        const LogEntry &e = entries[i];
        if (modF != "All Modules" && e.module != modF) continue;
        if (lvlF != "All Levels" && e.level != lvlF) continue;
        if (!txtF.isEmpty() && !e.message.toLower().contains(txtF) && !e.module.toLower().contains(txtF)) continue;

        const int row = m_table->rowCount();
        m_table->insertRow(row);

        auto *t = new QTableWidgetItem(e.timestamp.toString("yyyy-MM-dd hh:mm:ss"));
        t->setForeground(QColor("#94A3B8"));
        auto *m = new QTableWidgetItem(e.module);
        auto *l = new QTableWidgetItem(e.level);
        if (e.level == "ERROR") l->setForeground(QColor("#F87171"));
        else if (e.level == "WARN") l->setForeground(QColor("#FBBF24"));
        else if (e.level == "SUCCESS") l->setForeground(QColor("#34D399"));
        else l->setForeground(QColor("#38BDF8"));
        QFont f = l->font();
        f.setBold(true);
        l->setFont(f);

        m_table->setItem(row, 0, t);
        m_table->setItem(row, 1, m);
        m_table->setItem(row, 2, l);
        m_table->setItem(row, 3, new QTableWidgetItem(e.message));
    }
}

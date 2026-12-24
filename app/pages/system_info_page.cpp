#include "system_info_page.h"
#include "../services/fleet_service.h"
#include "../services/traffic_service.h"
#include "../widgets/ui_helpers.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>

SystemInfoPage::SystemInfoPage(FleetService *fleet, TrafficService *traffic, QWidget *parent)
    : QWidget(parent), m_fleet(fleet), m_traffic(traffic) {
    setObjectName("pageRoot");

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    QHBoxLayout *header = new QHBoxLayout();
    QVBoxLayout *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    titleCol->addWidget(UiHelpers::createPageTitle("System Information & Diagnostics", this));
    titleCol->addWidget(UiHelpers::createPageSubtitle(
        "Runtime environment, verified backend executable paths, and IPC architecture.", this));
    header->addLayout(titleCol);
    header->addStretch();

    QPushButton *btnRefresh = new QPushButton("Re-check Binaries", this);
    btnRefresh->setCursor(Qt::PointingHandCursor);
    connect(btnRefresh, &QPushButton::clicked, this, &SystemInfoPage::refreshDiagnostics);
    header->addWidget(btnRefresh);
    root->addLayout(header);

    // Runtime Card
    QFrame *envCard = UiHelpers::createCard("card", this);
    QVBoxLayout *el = new QVBoxLayout(envCard);
    el->setContentsMargins(18, 16, 18, 16);
    el->setSpacing(6);
    el->addWidget(UiHelpers::createSectionLabel("Application Runtime", envCard));
    el->addWidget(new QLabel("Application:  B13 Warehouse Robot Coordinator", envCard));
    el->addWidget(new QLabel(QString("Qt Version:  %1").arg(qVersion()), envCard));
    el->addWidget(new QLabel(QString("Executable Directory:  %1").arg(QCoreApplication::applicationDirPath()), envCard));
    el->addWidget(new QLabel("xv6 Component:  Preserved untouched (not modified by GUI)", envCard));
    root->addWidget(envCard);

    // Backend Binaries Table
    QFrame *binCard = UiHelpers::createCard("card", this);
    QVBoxLayout *bl = new QVBoxLayout(binCard);
    bl->setContentsMargins(18, 16, 18, 16);
    bl->setSpacing(10);
    bl->addWidget(UiHelpers::createSectionLabel("Backend Executable Verification", binCard));

    m_binTable = new QTableWidget(0, 3, binCard);
    m_binTable->setHorizontalHeaderLabels({"Component", "Expected Path", "Status"});
    m_binTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_binTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_binTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_binTable->verticalHeader()->setVisible(false);
    m_binTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_binTable->setAlternatingRowColors(true);
    bl->addWidget(m_binTable, 1);
    root->addWidget(binCard, 1);

    refreshDiagnostics();
}

void SystemInfoPage::refreshDiagnostics() {
    struct Entry {
        QString label;
        QString path;
    };

    const QList<Entry> list = {
        {"M1 — fleet_controller", m_fleet->executablePath()},
        {"M1 — robot",            QDir(m_fleet->workingDir()).filePath("robot")},
        {"M2 — process_manager",  m_traffic->processManagerPath()},
        {"M2 — route_planner",    m_traffic->routePlannerPath()},
        {"M2 — traffic_manager",  m_traffic->trafficManagerPath()},
    };

    m_binTable->setRowCount(list.size());
    for (int i = 0; i < list.size(); i++) {
        QFileInfo fi(list[i].path);
        const bool ok = fi.exists() && fi.isExecutable();

        m_binTable->setItem(i, 0, new QTableWidgetItem(list[i].label));
        m_binTable->setItem(i, 1, new QTableWidgetItem(list[i].path));

        auto *st = new QTableWidgetItem(ok ? "Ready (Executable)" : "Missing / Not Executable");
        st->setForeground(ok ? QColor("#34D399") : QColor("#F87171"));
        QFont f = st->font();
        f.setBold(true);
        st->setFont(f);
        m_binTable->setItem(i, 2, st);
    }
}

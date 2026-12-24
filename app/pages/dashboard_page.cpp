#include "dashboard_page.h"
#include "../services/fleet_service.h"
#include "../services/traffic_service.h"
#include "../services/inventory_service.h"
#include "../services/log_service.h"
#include "../widgets/ui_helpers.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QScrollArea>

static void applyStatusBadge(QLabel *b, const QString &text, const QString &kind) {
    if (kind == "success" || kind == "ok") {
        UiHelpers::styleBadge(b, text, "#064E3B", "#6EE7B7", "#059669");
    } else if (kind == "running") {
        UiHelpers::styleBadge(b, text, "#0C4A6E", "#7DD3FC", "#0284C7");
    } else if (kind == "warn") {
        UiHelpers::styleBadge(b, text, "#78350F", "#FCD34D", "#D97706");
    } else if (kind == "error") {
        UiHelpers::styleBadge(b, text, "#7F1D1D", "#FCA5A5", "#DC2626");
    } else {
        UiHelpers::styleBadge(b, text, "#1E293B", "#94A3B8", "#334155");
    }
}

DashboardPage::DashboardPage(FleetService *fleet, TrafficService *traffic,
                             InventoryService *inventory, LogService *logger,
                             QWidget *parent)
    : QWidget(parent), m_fleet(fleet), m_traffic(traffic),
      m_inventory(inventory), m_logger(logger) {
    setObjectName("pageRoot");

    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    QWidget *content = new QWidget(scroll);
    content->setObjectName("pageRoot");
    QVBoxLayout *root = new QVBoxLayout(content);
    root->setContentsMargins(24, 20, 24, 24);
    root->setSpacing(18);

    // Header
    QHBoxLayout *header = new QHBoxLayout();
    QVBoxLayout *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    titleCol->addWidget(UiHelpers::createPageTitle("Operations Dashboard", content));
    titleCol->addWidget(UiHelpers::createPageSubtitle(
        "Unified overview of Fleet Controller, Path & Traffic, Inventory, and Charging status.", content));
    header->addLayout(titleCol);
    header->addStretch();

    QPushButton *btnGoFleet = new QPushButton("Open Fleet", content);
    btnGoFleet->setObjectName("btnPrimary");
    btnGoFleet->setCursor(Qt::PointingHandCursor);
    connect(btnGoFleet, &QPushButton::clicked, this, [this]() { emit navigateTo(1); });

    QPushButton *btnGoMap = new QPushButton("Open Map", content);
    btnGoMap->setCursor(Qt::PointingHandCursor);
    connect(btnGoMap, &QPushButton::clicked, this, [this]() { emit navigateTo(2); });

    header->addWidget(btnGoFleet);
    header->addWidget(btnGoMap);
    root->addLayout(header);

    // KPI Row
    QHBoxLayout *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(14);

    auto c1 = UiHelpers::createKpiCard("ROBOT SLOTS (M1)", "0 / 3", "Working / Configured slots", "#38BDF8", content);
    m_kpiSlots = c1.valueLabel;
    m_kpiSlotsSub = c1.subtitleLabel;

    auto c2 = UiHelpers::createKpiCard("ACTIVE / WAITING ORDERS", "6", "Fleet controller queue", "#FBBF24", content);
    m_kpiActiveOrders = c2.valueLabel;
    m_kpiActiveOrdersSub = c2.subtitleLabel;

    auto c3 = UiHelpers::createKpiCard("COMPLETED ORDERS", "0 / 6", "Reaped by waitpid()", "#34D399", content);
    m_kpiDoneOrders = c3.valueLabel;
    m_kpiDoneOrdersSub = c3.subtitleLabel;

    auto c4 = UiHelpers::createKpiCard("INVENTORY STOCK", "0", "Total units across SKUs", "#A78BFA", content);
    m_kpiInventory = c4.valueLabel;
    m_kpiInventorySub = c4.subtitleLabel;

    kpiRow->addWidget(c1.frame);
    kpiRow->addWidget(c2.frame);
    kpiRow->addWidget(c3.frame);
    kpiRow->addWidget(c4.frame);
    root->addLayout(kpiRow);

    // Middle Row: Backend Status + Progress Overview
    QHBoxLayout *midRow = new QHBoxLayout();
    midRow->setSpacing(14);

    // Backend Connections Card
    QFrame *statusCard = UiHelpers::createCard("card", content);
    QVBoxLayout *stLayout = new QVBoxLayout(statusCard);
    stLayout->setContentsMargins(18, 16, 18, 16);
    stLayout->setSpacing(12);
    stLayout->addWidget(UiHelpers::createSectionLabel("Subsystem & Backend Status", statusCard));

    auto addStatusRow = [&](const QString &name, const QString &detail, QLabel **badgeOut) {
        QHBoxLayout *row = new QHBoxLayout();
        QVBoxLayout *textCol = new QVBoxLayout();
        textCol->setSpacing(1);
        QLabel *n = new QLabel(name, statusCard);
        n->setStyleSheet("color: #F1F5F9; font-weight: 600;");
        QLabel *d = new QLabel(detail, statusCard);
        d->setStyleSheet("color: #64748B; font-size: 11px;");
        textCol->addWidget(n);
        textCol->addWidget(d);

        QLabel *badge = UiHelpers::createBadge("Ready", "#1E293B", "#94A3B8", "#334155", statusCard);
        badge->setMinimumWidth(100);
        *badgeOut = badge;

        row->addLayout(textCol);
        row->addStretch();
        row->addWidget(badge);
        stLayout->addLayout(row);
    };

    addStatusRow("Module 1 — Fleet Controller", "fork/exec, pipe, SIGSTOP/SIGCONT, FIFO", &m_fleetBadge);
    addStatusRow("Module 2 — Path & Traffic", "process_manager, BFS/A*, traffic_manager", &m_trafficBadge);
    addStatusRow("Module 3 — Inventory Engine", "In-process mutex-protected Inventory class", &m_invBadge);

    stLayout->addWidget(UiHelpers::createDivider(false, statusCard));

    QHBoxLayout *zoneRow = new QHBoxLayout();
    zoneRow->setSpacing(10);
    m_zoneABadge = UiHelpers::createBadge("Zone A: Running", "#064E3B", "#6EE7B7", "#059669", statusCard);
    m_zoneBBadge = UiHelpers::createBadge("Zone B: Running", "#064E3B", "#6EE7B7", "#059669", statusCard);
    zoneRow->addWidget(m_zoneABadge);
    zoneRow->addWidget(m_zoneBBadge);
    zoneRow->addStretch();
    stLayout->addLayout(zoneRow);

    // Operational Progress Card
    QFrame *progCard = UiHelpers::createCard("card", content);
    QVBoxLayout *prLayout = new QVBoxLayout(progCard);
    prLayout->setContentsMargins(18, 16, 18, 16);
    prLayout->setSpacing(12);
    prLayout->addWidget(UiHelpers::createSectionLabel("Live Operational Progress", progCard));

    m_ordersProgressText = new QLabel("Fleet Orders: 0 / 6 completed", progCard);
    m_ordersProgressText->setStyleSheet("color: #CBD5E1; font-weight: 600;");
    m_ordersProgress = new QProgressBar(progCard);
    m_ordersProgress->setRange(0, FleetService::TOTAL_ORDERS);
    m_ordersProgress->setValue(0);
    m_ordersProgress->setFixedHeight(20);
    prLayout->addWidget(m_ordersProgressText);
    prLayout->addWidget(m_ordersProgress);

    m_routeProgressText = new QLabel("Path & Traffic Route: No active route loaded", progCard);
    m_routeProgressText->setStyleSheet("color: #CBD5E1; font-weight: 600;");
    m_routeProgress = new QProgressBar(progCard);
    m_routeProgress->setRange(0, 100);
    m_routeProgress->setValue(0);
    m_routeProgress->setFixedHeight(20);
    prLayout->addWidget(m_routeProgressText);
    prLayout->addWidget(m_routeProgress);

    QHBoxLayout *posRow = new QHBoxLayout();
    m_r1PosLabel = new QLabel("Traffic R1: —", progCard);
    m_r1PosLabel->setStyleSheet("color: #94A3B8; font-size: 12px;");
    m_r2PosLabel = new QLabel("Traffic R2: —", progCard);
    m_r2PosLabel->setStyleSheet("color: #94A3B8; font-size: 12px;");
    posRow->addWidget(m_r1PosLabel);
    posRow->addWidget(m_r2PosLabel);
    posRow->addStretch();
    prLayout->addLayout(posRow);

    prLayout->addWidget(UiHelpers::createDivider(false, progCard));

    QLabel *chargingNote = new QLabel(
        "Battery & Charging Telemetry: No live backend IPC connected. "
        "Module 3 GUI exposes static reference labels only (Bay 1: Available, Bay 2: Occupied).",
        progCard);
    chargingNote->setWordWrap(true);
    chargingNote->setStyleSheet("color: #94A3B8; font-size: 11px;");
    prLayout->addWidget(chargingNote);

    midRow->addWidget(statusCard, 1);
    midRow->addWidget(progCard, 1);
    root->addLayout(midRow);

    // Recent System Activity
    QFrame *actCard = UiHelpers::createCard("card", content);
    QVBoxLayout *actLayout = new QVBoxLayout(actCard);
    actLayout->setContentsMargins(18, 16, 18, 16);
    actLayout->setSpacing(10);

    QHBoxLayout *actHeader = new QHBoxLayout();
    actHeader->addWidget(UiHelpers::createSectionLabel("Recent System Activity", actCard));
    actHeader->addStretch();
    QPushButton *btnAllLogs = new QPushButton("View All Logs", actCard);
    btnAllLogs->setCursor(Qt::PointingHandCursor);
    btnAllLogs->setFixedHeight(30);
    connect(btnAllLogs, &QPushButton::clicked, this, [this]() { emit navigateTo(5); });
    actHeader->addWidget(btnAllLogs);
    actLayout->addLayout(actHeader);

    m_activityTable = new QTableWidget(0, 4, actCard);
    m_activityTable->setHorizontalHeaderLabels({"Time", "Module", "Level", "Event"});
    m_activityTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_activityTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_activityTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_activityTable->horizontalHeader()->setStretchLastSection(true);
    m_activityTable->verticalHeader()->setVisible(false);
    m_activityTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_activityTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_activityTable->setAlternatingRowColors(true);
    m_activityTable->setMinimumHeight(210);
    actLayout->addWidget(m_activityTable);

    root->addWidget(actCard, 1);

    scroll->setWidget(content);
    outer->addWidget(scroll);

    connect(m_fleet, &FleetService::stateChanged, this, &DashboardPage::refresh);
    connect(m_traffic, &TrafficService::stateChanged, this, &DashboardPage::refresh);
    connect(m_inventory, &InventoryService::inventoryChanged, this, &DashboardPage::refresh);
    connect(m_logger, &LogService::entryAdded, this, &DashboardPage::refreshActivity);
    connect(m_logger, &LogService::cleared, this, &DashboardPage::refreshActivity);

    refresh();
    refreshActivity();
}

void DashboardPage::refresh() {
    const int working = m_fleet->workingCount();
    const int waiting = m_fleet->waitingCount();
    const int done = m_fleet->doneCount();
    const int issue = m_fleet->issueCount();

    m_kpiSlots->setText(QString("%1 / %2").arg(working).arg(FleetService::ROBOT_SLOTS));
    m_kpiSlotsSub->setText(m_fleet->isRunning()
        ? QString("fleet_controller PID %1 active").arg(m_fleet->controllerPid())
        : "Controller idle (3 concurrent slots)");

    m_kpiActiveOrders->setText(QString::number(working + waiting));
    m_kpiActiveOrdersSub->setText(QString("%1 working, %2 waiting, %3 stopped/restarted")
                                      .arg(working).arg(waiting).arg(issue));

    m_kpiDoneOrders->setText(QString("%1 / %2").arg(done).arg(FleetService::TOTAL_ORDERS));
    m_kpiDoneOrdersSub->setText(done == FleetService::TOTAL_ORDERS
        ? "All fleet orders reaped cleanly"
        : "Completed via waitpid() monitoring");

    m_kpiInventory->setText(QString::number(m_inventory->totalUnits()));
    m_kpiInventorySub->setText(QString("%1 SKUs, %2 low-stock (<=10)")
                                   .arg(m_inventory->skuCount())
                                   .arg(m_inventory->lowStockCount()));

    applyStatusBadge(m_fleetBadge,
                     m_fleet->executableExists() ? m_fleet->statusText() : "Missing Bin",
                     m_fleet->executableExists() ? m_fleet->statusKind() : "error");

    applyStatusBadge(m_trafficBadge,
                     m_traffic->binariesExist() ? m_traffic->statusText() : "Missing Bin",
                     m_traffic->binariesExist() ? m_traffic->statusKind() : "error");

    applyStatusBadge(m_invBadge, "Connected", "ok");

    applyStatusBadge(m_zoneABadge,
                     m_fleet->isZoneAStopped() ? "Zone A: STOPPED" : "Zone A: Running",
                     m_fleet->isZoneAStopped() ? "error" : "ok");
    applyStatusBadge(m_zoneBBadge,
                     m_fleet->isZoneBStopped() ? "Zone B: STOPPED" : "Zone B: Running",
                     m_fleet->isZoneBStopped() ? "error" : "ok");

    m_ordersProgress->setValue(done);
    m_ordersProgressText->setText(QString("Fleet Orders: %1 / %2 completed (%3 working)")
                                      .arg(done).arg(FleetService::TOTAL_ORDERS).arg(working));

    if (m_traffic->isRouteLoaded() && m_traffic->route().size() > 1) {
        const int maxIdx = m_traffic->route().size() - 1;
        const int pct = (m_traffic->robot1Step() * 100) / qMax(1, maxIdx);
        m_routeProgress->setValue(pct);
        m_routeProgressText->setText(QString("Path & Traffic Route (R1): %1 / %2 waypoints")
                                         .arg(m_traffic->robot1Step()).arg(maxIdx));
        const QPoint p1 = m_traffic->robot1Pos();
        const QPoint p2 = m_traffic->robot2Pos();
        m_r1PosLabel->setText(QString("Traffic R1: (row %1, col %2)").arg(p1.y()).arg(p1.x()));
        m_r2PosLabel->setText(QString("Traffic R2: (row %1, col %2)").arg(p2.y()).arg(p2.x()));
    } else {
        m_routeProgress->setValue(0);
        m_routeProgressText->setText("Path & Traffic Route: No active route loaded");
        m_r1PosLabel->setText("Traffic R1: —");
        m_r2PosLabel->setText("Traffic R2: —");
    }
}

void DashboardPage::refreshActivity() {
    const auto &entries = m_logger->entries();
    const int showCount = qMin(8, entries.size());
    m_activityTable->setRowCount(showCount);

    for (int i = 0; i < showCount; i++) {
        const LogEntry &e = entries[entries.size() - 1 - i];
        auto *t = new QTableWidgetItem(e.timestamp.toString("hh:mm:ss"));
        t->setForeground(QColor("#94A3B8"));
        auto *mod = new QTableWidgetItem(e.module);
        auto *lvl = new QTableWidgetItem(e.level);
        if (e.level == "ERROR") lvl->setForeground(QColor("#F87171"));
        else if (e.level == "WARN") lvl->setForeground(QColor("#FBBF24"));
        else if (e.level == "SUCCESS") lvl->setForeground(QColor("#34D399"));
        else lvl->setForeground(QColor("#38BDF8"));
        auto *msg = new QTableWidgetItem(e.message);

        m_activityTable->setItem(i, 0, t);
        m_activityTable->setItem(i, 1, mod);
        m_activityTable->setItem(i, 2, lvl);
        m_activityTable->setItem(i, 3, msg);
    }
}

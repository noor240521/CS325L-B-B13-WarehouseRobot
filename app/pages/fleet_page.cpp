#include "fleet_page.h"
#include "../services/fleet_service.h"
#include "../widgets/ui_helpers.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>

static QColor orderStateColor(const QString &state) {
    if (state == "Working")   return QColor("#38BDF8");
    if (state == "Done")      return QColor("#34D399");
    if (state == "Restarted") return QColor("#FBBF24");
    if (state == "Stopped")   return QColor("#F87171");
    return QColor("#94A3B8");
}

FleetPage::FleetPage(FleetService *fleet, QWidget *parent)
    : QWidget(parent), m_fleet(fleet) {
    setObjectName("pageRoot");

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // Header
    QHBoxLayout *header = new QHBoxLayout();
    QVBoxLayout *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    titleCol->addWidget(UiHelpers::createPageTitle("Fleet Management", this));
    titleCol->addWidget(UiHelpers::createPageSubtitle(
        "Module 1 (249589) — Process lifecycle (fork/exec/waitpid), POSIX signals, zones & emergency stop.", this));
    header->addLayout(titleCol);
    header->addStretch();

    m_pidLabel = new QLabel("Controller PID: —", this);
    m_pidLabel->setStyleSheet("color: #94A3B8; font-size: 12px; padding-right: 8px;");
    m_statusBadge = UiHelpers::createBadge("Ready", "#1E293B", "#94A3B8", "#334155", this);
    m_statusBadge->setMinimumWidth(115);

    header->addWidget(m_pidLabel);
    header->addWidget(m_statusBadge);
    root->addLayout(header);

    // KPI Row
    QHBoxLayout *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(12);
    auto cw = UiHelpers::createKpiCard("WAITING", "6", "Queued in dispatcher", "#94A3B8", this);
    auto ck = UiHelpers::createKpiCard("WORKING", "0", "Active robot processes", "#38BDF8", this);
    auto cd = UiHelpers::createKpiCard("DONE", "0", "Reaped & completed", "#34D399", this);
    auto ci = UiHelpers::createKpiCard("STOPPED / RESTARTED", "0", "Signal-affected orders", "#FBBF24", this);
    m_cntWaiting = cw.valueLabel;
    m_cntWorking = ck.valueLabel;
    m_cntDone = cd.valueLabel;
    m_cntIssue = ci.valueLabel;
    kpiRow->addWidget(cw.frame);
    kpiRow->addWidget(ck.frame);
    kpiRow->addWidget(cd.frame);
    kpiRow->addWidget(ci.frame);
    root->addLayout(kpiRow);

    // Controls Bar
    QFrame *ctrlCard = UiHelpers::createCard("card", this);
    QVBoxLayout *ctrlLayout = new QVBoxLayout(ctrlCard);
    ctrlLayout->setContentsMargins(16, 14, 16, 14);
    ctrlLayout->setSpacing(12);

    QHBoxLayout *primaryRow = new QHBoxLayout();
    primaryRow->setSpacing(10);
    m_btnStart = new QPushButton("Start Fleet Orders", ctrlCard);
    m_btnStart->setObjectName("btnSuccess");
    m_btnStart->setCursor(Qt::PointingHandCursor);

    m_btnShutdown = new QPushButton("Graceful Shutdown (SIGINT)", ctrlCard);
    m_btnShutdown->setCursor(Qt::PointingHandCursor);

    m_btnEstop = new QPushButton("EMERGENCY STOP (All Zones)", ctrlCard);
    m_btnEstop->setObjectName("btnDanger");
    m_btnEstop->setCursor(Qt::PointingHandCursor);

    m_btnResumeAll = new QPushButton("Resume All Zones", ctrlCard);
    m_btnResumeAll->setObjectName("btnPrimary");
    m_btnResumeAll->setCursor(Qt::PointingHandCursor);

    primaryRow->addWidget(m_btnStart);
    primaryRow->addWidget(m_btnShutdown);
    primaryRow->addStretch();
    primaryRow->addWidget(m_btnEstop);
    primaryRow->addWidget(m_btnResumeAll);
    ctrlLayout->addLayout(primaryRow);

    // Zone Control Row
    QHBoxLayout *zoneRow = new QHBoxLayout();
    zoneRow->setSpacing(12);

    auto makeZoneBox = [&](const QString &title, const QString &desc,
                           QLabel **badgeOut, QPushButton **stopOut, QPushButton **resOut) {
        QFrame *zf = UiHelpers::createCard("subcard", ctrlCard);
        QHBoxLayout *zl = new QHBoxLayout(zf);
        zl->setContentsMargins(12, 9, 12, 9);
        zl->setSpacing(10);

        QVBoxLayout *info = new QVBoxLayout();
        info->setSpacing(1);
        QLabel *t = new QLabel(title, zf);
        t->setStyleSheet("color: #F1F5F9; font-weight: 700;");
        QLabel *d = new QLabel(desc, zf);
        d->setStyleSheet("color: #64748B; font-size: 11px;");
        info->addWidget(t);
        info->addWidget(d);

        *badgeOut = UiHelpers::createBadge("RUNNING", "#064E3B", "#6EE7B7", "#059669", zf);
        *stopOut = new QPushButton("Stop", zf);
        (*stopOut)->setObjectName("btnWarning");
        (*stopOut)->setCursor(Qt::PointingHandCursor);
        *resOut = new QPushButton("Resume", zf);
        (*resOut)->setCursor(Qt::PointingHandCursor);

        zl->addLayout(info);
        zl->addWidget(*badgeOut);
        zl->addStretch();
        zl->addWidget(*stopOut);
        zl->addWidget(*resOut);
        return zf;
    };

    zoneRow->addWidget(makeZoneBox("Zone A", "Odd orders (#1, #3, #5)", &m_zoneABadge, &m_btnStopA, &m_btnResumeA), 1);
    zoneRow->addWidget(makeZoneBox("Zone B", "Even orders (#2, #4, #6)", &m_zoneBBadge, &m_btnStopB, &m_btnResumeB), 1);
    ctrlLayout->addLayout(zoneRow);
    root->addWidget(ctrlCard);

    // Split Area: Orders Table + Live Controller Output
    QHBoxLayout *bodyRow = new QHBoxLayout();
    bodyRow->setSpacing(14);

    QFrame *tableCard = UiHelpers::createCard("card", this);
    QVBoxLayout *tl = new QVBoxLayout(tableCard);
    tl->setContentsMargins(16, 14, 16, 14);
    tl->setSpacing(10);
    tl->addWidget(UiHelpers::createSectionLabel("Order Dispatch & Process Table", tableCard));

    m_ordersTable = new QTableWidget(FleetService::TOTAL_ORDERS, 5, tableCard);
    m_ordersTable->setHorizontalHeaderLabels({"Order", "Zone", "State", "Progress", "Reaped PID"});
    m_ordersTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_ordersTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_ordersTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_ordersTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_ordersTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_ordersTable->verticalHeader()->setVisible(false);
    m_ordersTable->verticalHeader()->setDefaultSectionSize(42);
    m_ordersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_ordersTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_ordersTable->setAlternatingRowColors(true);

    for (int i = 0; i < FleetService::TOTAL_ORDERS; i++) {
        m_ordersTable->setItem(i, 0, new QTableWidgetItem(QString("Order #%1").arg(i + 1)));
        m_ordersTable->setItem(i, 1, new QTableWidgetItem((i % 2 == 0) ? "Zone A" : "Zone B"));
        m_ordersTable->setItem(i, 2, new QTableWidgetItem("Waiting"));
        auto *bar = new QProgressBar(m_ordersTable);
        bar->setRange(0, FleetService::MAX_STEPS);
        bar->setValue(0);
        bar->setFormat("%v / 5 steps");
        QWidget *wrap = new QWidget(m_ordersTable);
        QHBoxLayout *wl = new QHBoxLayout(wrap);
        wl->setContentsMargins(6, 7, 6, 7);
        wl->addWidget(bar);
        m_ordersTable->setCellWidget(i, 3, wrap);
        m_ordersTable->setItem(i, 4, new QTableWidgetItem("—"));
    }
    tl->addWidget(m_ordersTable, 1);

    QFrame *conCard = UiHelpers::createCard("card", this);
    QVBoxLayout *cl = new QVBoxLayout(conCard);
    cl->setContentsMargins(16, 14, 16, 14);
    cl->setSpacing(10);
    QHBoxLayout *ch = new QHBoxLayout();
    ch->addWidget(UiHelpers::createSectionLabel("Controller Console Output", conCard));
    ch->addStretch();
    QPushButton *btnClear = new QPushButton("Clear", conCard);
    btnClear->setFixedHeight(26);
    btnClear->setCursor(Qt::PointingHandCursor);
    ch->addWidget(btnClear);
    cl->addLayout(ch);

    m_console = new QPlainTextEdit(conCard);
    m_console->setReadOnly(true);
    m_console->setMaximumBlockCount(400);
    m_console->setPlaceholderText("Live stdout from ./fleet_controller will appear here...");
    cl->addWidget(m_console, 1);

    bodyRow->addWidget(tableCard, 3);
    bodyRow->addWidget(conCard, 2);
    root->addLayout(bodyRow, 1);

    // Connections
    connect(btnClear, &QPushButton::clicked, m_console, &QPlainTextEdit::clear);
    connect(m_btnStart, &QPushButton::clicked, this, [this]() {
        if (!m_fleet->startOrders()) {
            QMessageBox::warning(this, "Fleet Controller",
                "Could not start fleet_controller. Ensure it and ./robot are built in module1-249589/.");
        }
    });
    connect(m_btnShutdown, &QPushButton::clicked, this, [this]() {
        m_fleet->shutdownController();
    });
    connect(m_btnEstop, &QPushButton::clicked, this, [this]() {
        auto ans = QMessageBox::question(this, "Confirm Emergency Stop",
            "Send ESTOP (SIGSTOP) to all active robot process groups in Zone A and Zone B?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (ans == QMessageBox::Yes) {
            m_fleet->emergencyStopAll();
        }
    });
    connect(m_btnResumeAll, &QPushButton::clicked, this, [this]() { m_fleet->resumeAll(); });
    connect(m_btnStopA, &QPushButton::clicked, this, [this]() { m_fleet->stopZone('A'); });
    connect(m_btnResumeA, &QPushButton::clicked, this, [this]() { m_fleet->resumeZone('A'); });
    connect(m_btnStopB, &QPushButton::clicked, this, [this]() { m_fleet->stopZone('B'); });
    connect(m_btnResumeB, &QPushButton::clicked, this, [this]() { m_fleet->resumeZone('B'); });

    connect(m_fleet, &FleetService::stateChanged, this, &FleetPage::refresh);
    connect(m_fleet, &FleetService::consoleLine, this, [this](const QString &line) {
        m_console->appendPlainText(line);
    });

    refresh();
}

void FleetPage::refresh() {
    const bool running = m_fleet->isRunning();
    m_btnStart->setEnabled(!running);
    m_btnShutdown->setEnabled(running);
    m_btnEstop->setEnabled(running);
    m_btnResumeAll->setEnabled(running);
    m_btnStopA->setEnabled(running);
    m_btnResumeA->setEnabled(running);
    m_btnStopB->setEnabled(running);
    m_btnResumeB->setEnabled(running);

    m_pidLabel->setText(running
        ? QString("Controller PID: %1").arg(m_fleet->controllerPid())
        : "Controller PID: —");

    const QString kind = m_fleet->statusKind();
    if (kind == "success") UiHelpers::styleBadge(m_statusBadge, m_fleet->statusText(), "#064E3B", "#6EE7B7", "#059669");
    else if (kind == "running") UiHelpers::styleBadge(m_statusBadge, m_fleet->statusText(), "#0C4A6E", "#7DD3FC", "#0284C7");
    else if (kind == "warn") UiHelpers::styleBadge(m_statusBadge, m_fleet->statusText(), "#78350F", "#FCD34D", "#D97706");
    else if (kind == "error") UiHelpers::styleBadge(m_statusBadge, m_fleet->statusText(), "#7F1D1D", "#FCA5A5", "#DC2626");
    else UiHelpers::styleBadge(m_statusBadge, m_fleet->statusText(), "#1E293B", "#94A3B8", "#334155");

    m_cntWaiting->setText(QString::number(m_fleet->waitingCount()));
    m_cntWorking->setText(QString::number(m_fleet->workingCount()));
    m_cntDone->setText(QString::number(m_fleet->doneCount()));
    m_cntIssue->setText(QString::number(m_fleet->issueCount()));

    UiHelpers::styleBadge(m_zoneABadge,
        m_fleet->isZoneAStopped() ? "STOPPED" : "RUNNING",
        m_fleet->isZoneAStopped() ? "#7F1D1D" : "#064E3B",
        m_fleet->isZoneAStopped() ? "#FCA5A5" : "#6EE7B7",
        m_fleet->isZoneAStopped() ? "#DC2626" : "#059669");

    UiHelpers::styleBadge(m_zoneBBadge,
        m_fleet->isZoneBStopped() ? "STOPPED" : "RUNNING",
        m_fleet->isZoneBStopped() ? "#7F1D1D" : "#064E3B",
        m_fleet->isZoneBStopped() ? "#FCA5A5" : "#6EE7B7",
        m_fleet->isZoneBStopped() ? "#DC2626" : "#059669");

    const auto &orders = m_fleet->orders();
    for (int i = 0; i < orders.size() && i < m_ordersTable->rowCount(); i++) {
        const auto &o = orders[i];
        auto *stItem = m_ordersTable->item(i, 2);
        stItem->setText(o.state);
        stItem->setForeground(orderStateColor(o.state));
        QFont f = stItem->font();
        f.setBold(true);
        stItem->setFont(f);

        if (QWidget *w = m_ordersTable->cellWidget(i, 3)) {
            if (auto *bar = w->findChild<QProgressBar*>()) {
                bar->setValue(o.step);
            }
        }
        m_ordersTable->item(i, 4)->setText(o.lastPid > 0 ? QString::number(o.lastPid) : "—");
    }
}

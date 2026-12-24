#include "traffic_page.h"
#include "../services/traffic_service.h"
#include "../widgets/ui_helpers.h"
#include "../widgets/warehouse_map_widget.h"

#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>

TrafficPage::TrafficPage(TrafficService *traffic, QWidget *parent)
    : QWidget(parent), m_traffic(traffic) {
    setObjectName("pageRoot");

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // Header
    QHBoxLayout *header = new QHBoxLayout();
    QVBoxLayout *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    titleCol->addWidget(UiHelpers::createPageTitle("Path & Traffic Management", this));
    titleCol->addWidget(UiHelpers::createPageSubtitle(
        "Module 2 (249580) — Route planner (BFS / A*), named FIFO permissions & Traffic Manager IPC.", this));
    header->addLayout(titleCol);
    header->addStretch();

    m_tmPidLabel = new QLabel("Traffic Manager PID: —", this);
    m_tmPidLabel->setStyleSheet("color: #94A3B8; font-size: 12px; padding-right: 8px;");
    m_statusBadge = UiHelpers::createBadge("Ready", "#1E293B", "#94A3B8", "#334155", this);
    m_statusBadge->setMinimumWidth(120);

    header->addWidget(m_tmPidLabel);
    header->addWidget(m_statusBadge);
    root->addLayout(header);

    // Main split: Map + Side Control Panel
    QHBoxLayout *mainRow = new QHBoxLayout();
    mainRow->setSpacing(14);

    // Map Card
    QFrame *mapCard = UiHelpers::createCard("card", this);
    QVBoxLayout *ml = new QVBoxLayout(mapCard);
    ml->setContentsMargins(14, 12, 14, 12);
    ml->setSpacing(8);
    QHBoxLayout *mapHdr = new QHBoxLayout();
    mapHdr->addWidget(UiHelpers::createSectionLabel("Live 10×10 Warehouse Floor Map", mapCard));
    mapHdr->addStretch();
    m_waypointsLabel = new QLabel("0 waypoints", mapCard);
    m_waypointsLabel->setStyleSheet("color: #38BDF8; font-size: 11px; font-weight: 700;");
    mapHdr->addWidget(m_waypointsLabel);
    ml->addLayout(mapHdr);

    m_map = new WarehouseMapWidget(mapCard);
    ml->addWidget(m_map, 1);

    // Right Control Card
    QFrame *sideCard = UiHelpers::createCard("card", this);
    sideCard->setFixedWidth(310);
    QVBoxLayout *sl = new QVBoxLayout(sideCard);
    sl->setContentsMargins(16, 14, 16, 14);
    sl->setSpacing(10);

    sl->addWidget(UiHelpers::createSectionLabel("Route Planner Input", sideCard));
    QGridLayout *grid = new QGridLayout();
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(6);

    m_startRow = new QSpinBox(sideCard); m_startRow->setRange(0, 9); m_startRow->setValue(0);
    m_startCol = new QSpinBox(sideCard); m_startCol->setRange(0, 9); m_startCol->setValue(0);
    m_goalRow = new QSpinBox(sideCard);  m_goalRow->setRange(0, 9);  m_goalRow->setValue(9);
    m_goalCol = new QSpinBox(sideCard);  m_goalCol->setRange(0, 9);  m_goalCol->setValue(9);
    m_algoCombo = new QComboBox(sideCard);
    m_algoCombo->addItem("BFS Algorithm", 1);
    m_algoCombo->addItem("A* Algorithm", 2);

    grid->addWidget(new QLabel("Start Row", sideCard), 0, 0);
    grid->addWidget(m_startRow, 0, 1);
    grid->addWidget(new QLabel("Start Col", sideCard), 0, 2);
    grid->addWidget(m_startCol, 0, 3);
    grid->addWidget(new QLabel("Goal Row", sideCard), 1, 0);
    grid->addWidget(m_goalRow, 1, 1);
    grid->addWidget(new QLabel("Goal Col", sideCard), 1, 2);
    grid->addWidget(m_goalCol, 1, 3);
    sl->addLayout(grid);
    sl->addWidget(m_algoCombo);

    sl->addWidget(UiHelpers::createDivider(false, sideCard));

    sl->addWidget(UiHelpers::createSectionLabel("Robot Telemetry", sideCard));
    m_r1Label = new QLabel("Robot 1: —", sideCard);
    m_r1Label->setStyleSheet("color: #34D399; font-weight: 600;");
    m_r2Label = new QLabel("Robot 2: —", sideCard);
    m_r2Label->setStyleSheet("color: #38BDF8; font-weight: 600;");
    m_progress = new QProgressBar(sideCard);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    m_progress->setFixedHeight(16);
    sl->addWidget(m_r1Label);
    sl->addWidget(m_r2Label);
    sl->addWidget(m_progress);

    sl->addWidget(UiHelpers::createDivider(false, sideCard));

    sl->addWidget(UiHelpers::createSectionLabel("Movement Controls", sideCard));
    m_btnStart = new QPushButton("Start Route & Backend", sideCard);
    m_btnStart->setObjectName("btnSuccess");
    m_btnStart->setCursor(Qt::PointingHandCursor);

    QHBoxLayout *prRow = new QHBoxLayout();
    m_btnPause = new QPushButton("Pause", sideCard);
    m_btnPause->setObjectName("btnWarning");
    m_btnPause->setCursor(Qt::PointingHandCursor);
    m_btnResume = new QPushButton("Resume", sideCard);
    m_btnResume->setObjectName("btnPrimary");
    m_btnResume->setCursor(Qt::PointingHandCursor);
    prRow->addWidget(m_btnPause);
    prRow->addWidget(m_btnResume);

    QHBoxLayout *srRow = new QHBoxLayout();
    m_btnEstop = new QPushButton("E-STOP", sideCard);
    m_btnEstop->setObjectName("btnDanger");
    m_btnEstop->setCursor(Qt::PointingHandCursor);
    m_btnReset = new QPushButton("Reset / Stop", sideCard);
    m_btnReset->setCursor(Qt::PointingHandCursor);
    srRow->addWidget(m_btnEstop);
    srRow->addWidget(m_btnReset);

    sl->addWidget(m_btnStart);
    sl->addLayout(prRow);
    sl->addLayout(srRow);

    sl->addWidget(UiHelpers::createDivider(false, sideCard));
    sl->addWidget(UiHelpers::createSectionLabel("Traffic Zone Controls", sideCard));

    QGridLayout *zGrid = new QGridLayout();
    zGrid->setSpacing(6);
    m_btnZ1Stop = new QPushButton("Zone 1 Stop", sideCard);
    m_btnZ1Res = new QPushButton("Zone 1 Resume", sideCard);
    m_btnZ2Stop = new QPushButton("Zone 2 Stop", sideCard);
    m_btnZ2Res = new QPushButton("Zone 2 Resume", sideCard);
    m_btnZ1Stop->setCursor(Qt::PointingHandCursor);
    m_btnZ1Res->setCursor(Qt::PointingHandCursor);
    m_btnZ2Stop->setCursor(Qt::PointingHandCursor);
    m_btnZ2Res->setCursor(Qt::PointingHandCursor);
    zGrid->addWidget(m_btnZ1Stop, 0, 0);
    zGrid->addWidget(m_btnZ1Res, 0, 1);
    zGrid->addWidget(m_btnZ2Stop, 1, 0);
    zGrid->addWidget(m_btnZ2Res, 1, 1);
    sl->addLayout(zGrid);
    sl->addStretch(1);

    mainRow->addWidget(mapCard, 1);
    mainRow->addWidget(sideCard, 0);
    root->addLayout(mainRow, 1);

    // Backend Console Drawer
    QFrame *conCard = UiHelpers::createCard("card", this);
    conCard->setFixedHeight(140);
    QVBoxLayout *cl = new QVBoxLayout(conCard);
    cl->setContentsMargins(14, 10, 14, 10);
    cl->setSpacing(6);
    QHBoxLayout *ch = new QHBoxLayout();
    ch->addWidget(UiHelpers::createSectionLabel("Backend IPC Output (process_manager / traffic_manager)", conCard));
    ch->addStretch();
    QPushButton *btnClr = new QPushButton("Clear", conCard);
    btnClr->setFixedHeight(24);
    btnClr->setCursor(Qt::PointingHandCursor);
    ch->addWidget(btnClr);
    cl->addLayout(ch);
    m_console = new QPlainTextEdit(conCard);
    m_console->setReadOnly(true);
    m_console->setMaximumBlockCount(400);
    m_console->setPlaceholderText("Live stdout from ./build/process_manager will appear here...");
    cl->addWidget(m_console, 1);
    root->addWidget(conCard);

    // Signals
    connect(btnClr, &QPushButton::clicked, m_console, &QPlainTextEdit::clear);
    connect(m_btnStart, &QPushButton::clicked, this, [this]() {
        bool ok = m_traffic->startBackend(
            m_startRow->value(), m_startCol->value(),
            m_goalRow->value(), m_goalCol->value(),
            m_algoCombo->currentData().toInt());
        if (!ok && !m_traffic->isRunning()) {
            QMessageBox::warning(this, "Path & Traffic Backend",
                "Could not start process_manager. Verify module2-249580/build/ binaries exist.");
        }
    });
    connect(m_btnPause, &QPushButton::clicked, this, [this]() { m_traffic->pauseRobots(); });
    connect(m_btnResume, &QPushButton::clicked, this, [this]() { m_traffic->resumeRobots(); });
    connect(m_btnEstop, &QPushButton::clicked, this, [this]() { m_traffic->emergencyStop(); });
    connect(m_btnReset, &QPushButton::clicked, this, [this]() { m_traffic->resetView(); });
    connect(m_btnZ1Stop, &QPushButton::clicked, this, [this]() { m_traffic->controlZone(0, true); });
    connect(m_btnZ1Res, &QPushButton::clicked, this, [this]() { m_traffic->controlZone(0, false); });
    connect(m_btnZ2Stop, &QPushButton::clicked, this, [this]() { m_traffic->controlZone(1, true); });
    connect(m_btnZ2Res, &QPushButton::clicked, this, [this]() { m_traffic->controlZone(1, false); });

    connect(m_traffic, &TrafficService::stateChanged, this, &TrafficPage::refresh);
    connect(m_traffic, &TrafficService::consoleLine, this, [this](const QString &line) {
        m_console->appendPlainText(line);
    });

    refresh();
}

void TrafficPage::refresh() {
    const bool running = m_traffic->isRunning();
    const bool hasTm = (m_traffic->trafficManagerPid() > 0 && running);

    m_btnStart->setEnabled(!running);
    m_btnPause->setEnabled(hasTm && !m_traffic->isEmergencyStopped());
    m_btnResume->setEnabled(hasTm);
    m_btnEstop->setEnabled(hasTm && !m_traffic->isEmergencyStopped());
    m_btnZ1Stop->setEnabled(hasTm && !m_traffic->isEmergencyStopped());
    m_btnZ1Res->setEnabled(hasTm && !m_traffic->isEmergencyStopped());
    m_btnZ2Stop->setEnabled(hasTm && !m_traffic->isEmergencyStopped());
    m_btnZ2Res->setEnabled(hasTm && !m_traffic->isEmergencyStopped());

    m_tmPidLabel->setText(hasTm
        ? QString("Traffic Manager PID: %1").arg(m_traffic->trafficManagerPid())
        : "Traffic Manager PID: —");

    const QString kind = m_traffic->statusKind();
    if (kind == "success") UiHelpers::styleBadge(m_statusBadge, m_traffic->statusText(), "#064E3B", "#6EE7B7", "#059669");
    else if (kind == "running") UiHelpers::styleBadge(m_statusBadge, m_traffic->statusText(), "#0C4A6E", "#7DD3FC", "#0284C7");
    else if (kind == "warn") UiHelpers::styleBadge(m_statusBadge, m_traffic->statusText(), "#78350F", "#FCD34D", "#D97706");
    else if (kind == "error") UiHelpers::styleBadge(m_statusBadge, m_traffic->statusText(), "#7F1D1D", "#FCA5A5", "#DC2626");
    else UiHelpers::styleBadge(m_statusBadge, m_traffic->statusText(), "#1E293B", "#94A3B8", "#334155");

    m_map->setRouteData(m_traffic->route(), m_traffic->robot1Step(),
                        m_traffic->robot2Step(), m_traffic->isRouteLoaded());
    m_map->setZoneStopped(m_traffic->isZoneStopped(0), m_traffic->isZoneStopped(1));

    if (m_traffic->isRouteLoaded()) {
        const int maxIdx = qMax(1, m_traffic->route().size() - 1);
        const QPoint p1 = m_traffic->robot1Pos();
        const QPoint p2 = m_traffic->robot2Pos();
        m_waypointsLabel->setText(QString("%1 waypoints (%2 steps)").arg(m_traffic->route().size()).arg(maxIdx));
        m_r1Label->setText(QString("Robot 1: (row %1, col %2)  •  step %3/%4")
                               .arg(p1.y()).arg(p1.x()).arg(m_traffic->robot1Step()).arg(maxIdx));
        m_r2Label->setText(QString("Robot 2: (row %1, col %2)  •  step %3/%4")
                               .arg(p2.y()).arg(p2.x()).arg(m_traffic->robot2Step()).arg(maxIdx));
        m_progress->setValue((m_traffic->robot1Step() * 100) / maxIdx);
    } else {
        m_waypointsLabel->setText("No route loaded");
        m_r1Label->setText("Robot 1: —");
        m_r2Label->setText("Robot 2: —");
        m_progress->setValue(0);
    }
}

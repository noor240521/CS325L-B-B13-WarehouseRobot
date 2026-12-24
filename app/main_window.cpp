#include "main_window.h"
#include "services/log_service.h"
#include "services/fleet_service.h"
#include "services/traffic_service.h"
#include "services/inventory_service.h"
#include "pages/dashboard_page.h"
#include "pages/fleet_page.h"
#include "pages/traffic_page.h"
#include "pages/inventory_page.h"
#include "pages/charging_page.h"
#include "pages/logs_page.h"
#include "pages/system_info_page.h"
#include "widgets/ui_helpers.h"

#include <QCloseEvent>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QStyle>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_logger(new LogService(this)),
      m_fleet(new FleetService(m_logger, this)),
      m_traffic(new TrafficService(m_logger, this)),
      m_inventory(new InventoryService(m_logger, this)) {

    setWindowTitle("B13 Warehouse Robot Coordinator");
    resize(1380, 820);
    setMinimumSize(1080, 680);

    m_logger->info("System", "B13 Warehouse Robot Coordinator initialized.");

    QWidget *central = new QWidget(this);
    QHBoxLayout *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ===== Sidebar =====
    QFrame *sidebar = new QFrame(central);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(238);
    QVBoxLayout *sbLayout = new QVBoxLayout(sidebar);
    sbLayout->setContentsMargins(14, 18, 14, 16);
    sbLayout->setSpacing(6);

    // Brand block
    QHBoxLayout *brandRow = new QHBoxLayout();
    brandRow->setSpacing(10);
    QLabel *logo = new QLabel("B13", sidebar);
    logo->setAlignment(Qt::AlignCenter);
    logo->setFixedSize(40, 40);
    logo->setStyleSheet(
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #0284C7, stop:1 #10B981);"
        "color: #FFFFFF; font-weight: 800; font-size: 14px; border-radius: 10px;");

    QVBoxLayout *brandText = new QVBoxLayout();
    brandText->setSpacing(0);
    QLabel *appName = new QLabel("B13 Coordinator", sidebar);
    appName->setStyleSheet("color: #F8FAFC; font-size: 14px; font-weight: 700;");
    QLabel *appSub = new QLabel("WAREHOUSE ROBOTICS OS", sidebar);
    appSub->setStyleSheet("color: #64748B; font-size: 9px; font-weight: 700; letter-spacing: 0.8px;");
    brandText->addWidget(appName);
    brandText->addWidget(appSub);
    brandRow->addWidget(logo);
    brandRow->addLayout(brandText);
    brandRow->addStretch();
    sbLayout->addLayout(brandRow);
    sbLayout->addSpacing(14);

    sbLayout->addWidget(UiHelpers::createSectionLabel("Navigation", sidebar));
    sbLayout->addSpacing(2);

    const QStringList navLabels = {
        "Dashboard",
        "Fleet Management",
        "Path & Traffic",
        "Inventory",
        "Battery & Charging",
        "Activity Logs",
        "System Info"
    };

    for (int i = 0; i < navLabels.size(); i++) {
        QPushButton *btn = new QPushButton(navLabels[i], sidebar);
        btn->setObjectName("navBtn");
        btn->setCursor(Qt::PointingHandCursor);
        btn->setProperty("active", i == 0);
        connect(btn, &QPushButton::clicked, this, [this, i]() { selectPage(i); });
        m_navButtons.append(btn);
        sbLayout->addWidget(btn);
    }

    sbLayout->addStretch(1);
    sbLayout->addWidget(UiHelpers::createDivider(false, sidebar));
    sbLayout->addSpacing(6);

    QLabel *modInfo = new QLabel("Modules 1, 2 & 3 Integrated\nQt 5 Widgets  •  Ubuntu Linux", sidebar);
    modInfo->setStyleSheet("color: #64748B; font-size: 11px; padding: 2px 4px;");
    sbLayout->addWidget(modInfo);

    // ===== Right Content Column (Topbar + Stacked Pages) =====
    QVBoxLayout *rightCol = new QVBoxLayout();
    rightCol->setContentsMargins(0, 0, 0, 0);
    rightCol->setSpacing(0);

    QFrame *topbar = new QFrame(central);
    topbar->setObjectName("topbar");
    topbar->setFixedHeight(52);
    QHBoxLayout *tbLayout = new QHBoxLayout(topbar);
    tbLayout->setContentsMargins(20, 0, 20, 0);
    tbLayout->setSpacing(10);

    QLabel *tbTitle = new QLabel("Industrial Robotics Control Center", topbar);
    tbTitle->setStyleSheet("color: #CBD5E1; font-size: 12px; font-weight: 600;");

    m_topFleetPill = UiHelpers::createBadge("Fleet: Ready", "#1E293B", "#94A3B8", "#334155", topbar);
    m_topTrafficPill = UiHelpers::createBadge("Traffic: Ready", "#1E293B", "#94A3B8", "#334155", topbar);

    m_clockLabel = new QLabel(QDateTime::currentDateTime().toString("hh:mm:ss"), topbar);
    m_clockLabel->setStyleSheet("color: #64748B; font-size: 12px; font-family: 'DejaVu Sans Mono', monospace; padding-left: 6px;");

    tbLayout->addWidget(tbTitle);
    tbLayout->addStretch();
    tbLayout->addWidget(m_topFleetPill);
    tbLayout->addWidget(m_topTrafficPill);
    tbLayout->addWidget(m_clockLabel);

    m_stack = new QStackedWidget(central);
    auto *dash = new DashboardPage(m_fleet, m_traffic, m_inventory, m_logger, m_stack);
    connect(dash, &DashboardPage::navigateTo, this, &MainWindow::selectPage);

    m_stack->addWidget(dash);
    m_stack->addWidget(new FleetPage(m_fleet, m_stack));
    m_stack->addWidget(new TrafficPage(m_traffic, m_stack));
    m_stack->addWidget(new InventoryPage(m_inventory, m_stack));
    m_stack->addWidget(new ChargingPage(m_stack));
    m_stack->addWidget(new LogsPage(m_logger, m_stack));
    m_stack->addWidget(new SystemInfoPage(m_fleet, m_traffic, m_stack));

    rightCol->addWidget(topbar);
    rightCol->addWidget(m_stack, 1);

    rootLayout->addWidget(sidebar);
    rootLayout->addLayout(rightCol, 1);
    setCentralWidget(central);

    connect(m_fleet, &FleetService::stateChanged, this, &MainWindow::updateTopStatus);
    connect(m_traffic, &TrafficService::stateChanged, this, &MainWindow::updateTopStatus);

    QTimer *clockTimer = new QTimer(this);
    connect(clockTimer, &QTimer::timeout, this, [this]() {
        m_clockLabel->setText(QDateTime::currentDateTime().toString("hh:mm:ss"));
    });
    clockTimer->start(1000);

    updateTopStatus();
    selectPage(0);
}

MainWindow::~MainWindow() = default;

void MainWindow::selectPage(int index) {
    if (index < 0 || index >= m_stack->count()) return;
    m_stack->setCurrentIndex(index);
    for (int i = 0; i < m_navButtons.size(); i++) {
        m_navButtons[i]->setProperty("active", i == index);
        m_navButtons[i]->style()->unpolish(m_navButtons[i]);
        m_navButtons[i]->style()->polish(m_navButtons[i]);
    }
}

void MainWindow::updateTopStatus() {
    auto applyPill = [](QLabel *pill, const QString &prefix, const QString &text, const QString &kind) {
        if (kind == "running") UiHelpers::styleBadge(pill, prefix + text, "#0C4A6E", "#7DD3FC", "#0284C7");
        else if (kind == "success") UiHelpers::styleBadge(pill, prefix + text, "#064E3B", "#6EE7B7", "#059669");
        else if (kind == "warn") UiHelpers::styleBadge(pill, prefix + text, "#78350F", "#FCD34D", "#D97706");
        else if (kind == "error") UiHelpers::styleBadge(pill, prefix + text, "#7F1D1D", "#FCA5A5", "#DC2626");
        else UiHelpers::styleBadge(pill, prefix + text, "#1E293B", "#94A3B8", "#334155");
    };

    applyPill(m_topFleetPill, "Fleet: ", m_fleet->statusText(), m_fleet->statusKind());
    applyPill(m_topTrafficPill, "Traffic: ", m_traffic->statusText(), m_traffic->statusKind());
}

void MainWindow::closeEvent(QCloseEvent *event) {
    m_fleet->shutdownController();
    m_traffic->stopBackend();
    event->accept();
}

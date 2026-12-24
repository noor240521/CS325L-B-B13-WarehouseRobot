#ifndef B13_DASHBOARD_PAGE_H
#define B13_DASHBOARD_PAGE_H

#include <QWidget>

class QLabel;
class QProgressBar;
class QTableWidget;
class FleetService;
class TrafficService;
class InventoryService;
class LogService;

class DashboardPage : public QWidget {
    Q_OBJECT
public:
    DashboardPage(FleetService *fleet, TrafficService *traffic,
                  InventoryService *inventory, LogService *logger,
                  QWidget *parent = nullptr);

signals:
    void navigateTo(int pageIndex);

private:
    void refresh();
    void refreshActivity();

    FleetService *m_fleet;
    TrafficService *m_traffic;
    InventoryService *m_inventory;
    LogService *m_logger;

    QLabel *m_kpiSlots;
    QLabel *m_kpiSlotsSub;
    QLabel *m_kpiActiveOrders;
    QLabel *m_kpiActiveOrdersSub;
    QLabel *m_kpiDoneOrders;
    QLabel *m_kpiDoneOrdersSub;
    QLabel *m_kpiInventory;
    QLabel *m_kpiInventorySub;

    QLabel *m_fleetBadge;
    QLabel *m_trafficBadge;
    QLabel *m_invBadge;
    QLabel *m_zoneABadge;
    QLabel *m_zoneBBadge;
    QLabel *m_r1PosLabel;
    QLabel *m_r2PosLabel;

    QProgressBar *m_ordersProgress;
    QLabel *m_ordersProgressText;
    QProgressBar *m_routeProgress;
    QLabel *m_routeProgressText;

    QTableWidget *m_activityTable;
};

#endif // B13_DASHBOARD_PAGE_H

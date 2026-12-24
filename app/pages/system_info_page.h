#ifndef B13_SYSTEM_INFO_PAGE_H
#define B13_SYSTEM_INFO_PAGE_H

#include <QWidget>

class QTableWidget;
class FleetService;
class TrafficService;

class SystemInfoPage : public QWidget {
    Q_OBJECT
public:
    SystemInfoPage(FleetService *fleet, TrafficService *traffic, QWidget *parent = nullptr);

private:
    void refreshDiagnostics();

    FleetService *m_fleet;
    TrafficService *m_traffic;
    QTableWidget *m_binTable;
};

#endif // B13_SYSTEM_INFO_PAGE_H

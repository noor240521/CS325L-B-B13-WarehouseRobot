#ifndef B13_MAIN_WINDOW_H
#define B13_MAIN_WINDOW_H

#include <QMainWindow>
#include <QVector>

class QLabel;
class QPushButton;
class QStackedWidget;
class LogService;
class FleetService;
class TrafficService;
class InventoryService;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void selectPage(int index);
    void updateTopStatus();

    LogService *m_logger;
    FleetService *m_fleet;
    TrafficService *m_traffic;
    InventoryService *m_inventory;

    QStackedWidget *m_stack;
    QVector<QPushButton*> m_navButtons;
    QLabel *m_topFleetPill;
    QLabel *m_topTrafficPill;
    QLabel *m_clockLabel;
};

#endif // B13_MAIN_WINDOW_H

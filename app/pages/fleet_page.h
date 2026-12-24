#ifndef B13_FLEET_PAGE_H
#define B13_FLEET_PAGE_H

#include <QWidget>

class QLabel;
class QPushButton;
class QTableWidget;
class QPlainTextEdit;
class FleetService;

class FleetPage : public QWidget {
    Q_OBJECT
public:
    explicit FleetPage(FleetService *fleet, QWidget *parent = nullptr);

private:
    void refresh();

    FleetService *m_fleet;
    QLabel *m_statusBadge;
    QLabel *m_pidLabel;

    QLabel *m_cntWaiting;
    QLabel *m_cntWorking;
    QLabel *m_cntDone;
    QLabel *m_cntIssue;

    QPushButton *m_btnStart;
    QPushButton *m_btnShutdown;
    QPushButton *m_btnEstop;
    QPushButton *m_btnResumeAll;
    QPushButton *m_btnStopA;
    QPushButton *m_btnResumeA;
    QPushButton *m_btnStopB;
    QPushButton *m_btnResumeB;

    QLabel *m_zoneABadge;
    QLabel *m_zoneBBadge;
    QTableWidget *m_ordersTable;
    QPlainTextEdit *m_console;
};

#endif // B13_FLEET_PAGE_H

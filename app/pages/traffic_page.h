#ifndef B13_TRAFFIC_PAGE_H
#define B13_TRAFFIC_PAGE_H

#include <QWidget>

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QSpinBox;
class TrafficService;
class WarehouseMapWidget;

class TrafficPage : public QWidget {
    Q_OBJECT
public:
    explicit TrafficPage(TrafficService *traffic, QWidget *parent = nullptr);

private:
    void refresh();

    TrafficService *m_traffic;
    WarehouseMapWidget *m_map;

    QLabel *m_statusBadge;
    QLabel *m_tmPidLabel;
    QLabel *m_r1Label;
    QLabel *m_r2Label;
    QLabel *m_waypointsLabel;
    QProgressBar *m_progress;

    QSpinBox *m_startRow;
    QSpinBox *m_startCol;
    QSpinBox *m_goalRow;
    QSpinBox *m_goalCol;
    QComboBox *m_algoCombo;

    QPushButton *m_btnStart;
    QPushButton *m_btnPause;
    QPushButton *m_btnResume;
    QPushButton *m_btnEstop;
    QPushButton *m_btnReset;
    QPushButton *m_btnZ1Stop;
    QPushButton *m_btnZ1Res;
    QPushButton *m_btnZ2Stop;
    QPushButton *m_btnZ2Res;

    QPlainTextEdit *m_console;
};

#endif // B13_TRAFFIC_PAGE_H

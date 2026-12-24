#ifndef B13_WAREHOUSE_MAP_WIDGET_H
#define B13_WAREHOUSE_MAP_WIDGET_H

#include <QWidget>
#include <QVector>
#include <QPoint>

class WarehouseMapWidget : public QWidget {
    Q_OBJECT
public:
    explicit WarehouseMapWidget(QWidget *parent = nullptr);

    void setRouteData(const QVector<QPoint> &route, int robot1Step, int robot2Step, bool routeLoaded);
    void setZoneStopped(bool zone1Stopped, bool zone2Stopped);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<QPoint> m_route;
    int m_robot1Step = 0;
    int m_robot2Step = 0;
    bool m_routeLoaded = false;
    bool m_zone1Stopped = false;
    bool m_zone2Stopped = false;
};

#endif // B13_WAREHOUSE_MAP_WIDGET_H

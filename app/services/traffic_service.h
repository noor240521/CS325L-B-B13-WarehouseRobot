#ifndef B13_TRAFFIC_SERVICE_H
#define B13_TRAFFIC_SERVICE_H

#include <QObject>
#include <QProcess>
#include <QPoint>
#include <QString>
#include <QVector>

class LogService;

class TrafficService : public QObject {
    Q_OBJECT
public:
    explicit TrafficService(LogService *logger, QObject *parent = nullptr);
    ~TrafficService() override;

    QString workingDir() const;
    QString processManagerPath() const;
    QString routePlannerPath() const;
    QString trafficManagerPath() const;
    bool binariesExist() const;

    bool isRunning() const;
    bool isEmergencyStopped() const { return m_emergencyStopped; }
    bool isRouteLoaded() const { return m_routeLoaded; }
    bool isZoneStopped(int zoneIndex) const { return (zoneIndex == 0) ? m_zone1Stopped : m_zone2Stopped; }
    qint64 trafficManagerPid() const { return m_trafficManagerPid; }

    const QVector<QPoint> &route() const { return m_route; }
    int robot1Step() const { return m_robot1Step; }
    int robot2Step() const { return m_robot2Step; }
    QPoint robot1Pos() const;
    QPoint robot2Pos() const;

    QString statusText() const { return m_statusText; }
    QString statusKind() const { return m_statusKind; }

    bool startBackend(int startRow, int startCol, int goalRow, int goalCol, int algorithmChoice);
    void stopBackend();
    void resetView();
    void pauseRobots();
    void resumeRobots();
    void emergencyStop();
    void controlZone(int zoneIndex, bool pause);

signals:
    void stateChanged();
    void consoleLine(const QString &line);
    void runningChanged(bool running);

private:
    void handleOutput();
    void parseLine(const QString &line);
    void setStatus(const QString &text, const QString &kind);

    LogService *m_logger;
    QProcess *m_process;
    QString m_outputBuffer;
    qint64 m_trafficManagerPid = -1;
    bool m_awaitingRouteLine = false;
    bool m_routeLoaded = false;
    bool m_emergencyStopped = false;
    bool m_zone1Stopped = false;
    bool m_zone2Stopped = false;

    QVector<QPoint> m_route;
    int m_robot1Step = 0;
    int m_robot2Step = 0;

    QString m_statusText = "Ready";
    QString m_statusKind = "ready";
};

#endif // B13_TRAFFIC_SERVICE_H

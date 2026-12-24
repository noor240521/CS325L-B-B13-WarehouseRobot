#ifndef B13_FLEET_SERVICE_H
#define B13_FLEET_SERVICE_H

#include <QObject>
#include <QProcess>
#include <QString>
#include <QVector>

class LogService;

struct FleetOrderState {
    int orderId;      // 1..6
    QString zone;     // "A" or "B"
    QString state;    // Waiting, Working, Done, Restarted, Stopped
    int step;         // 0..5
    qint64 lastPid;   // Reported by backend on reap, 0 if unknown
};

class FleetService : public QObject {
    Q_OBJECT
public:
    static constexpr int TOTAL_ORDERS = 6;
    static constexpr int ROBOT_SLOTS = 3;
    static constexpr int MAX_STEPS = 5;

    explicit FleetService(LogService *logger, QObject *parent = nullptr);
    ~FleetService() override;

    QString workingDir() const;
    QString executablePath() const;
    bool executableExists() const;
    bool robotExecutableExists() const;
    bool isRunning() const;

    const QVector<FleetOrderState> &orders() const { return m_orders; }
    bool isZoneAStopped() const { return m_zoneAStopped; }
    bool isZoneBStopped() const { return m_zoneBStopped; }
    QString statusText() const { return m_statusText; }
    QString statusKind() const { return m_statusKind; } // ready, running, warn, success, error

    int waitingCount() const;
    int workingCount() const;
    int doneCount() const;
    int issueCount() const;

    qint64 controllerPid() const;

    bool startOrders();
    void shutdownController();
    void emergencyStopAll();
    void resumeAll();
    void stopZone(char zoneLetter);
    void resumeZone(char zoneLetter);

signals:
    void stateChanged();
    void consoleLine(const QString &line);
    void runningChanged(bool running);

private:
    void resetOrders();
    void sendCommand(const QByteArray &cmd, const QString &description);
    void handleOutput();
    void parseLine(const QString &line);
    void setStatus(const QString &text, const QString &kind);

    LogService *m_logger;
    QProcess *m_process;
    QString m_pendingOutput;
    QVector<FleetOrderState> m_orders;
    bool m_zoneAStopped = false;
    bool m_zoneBStopped = false;
    QString m_statusText = "Ready";
    QString m_statusKind = "ready";
};

#endif // B13_FLEET_SERVICE_H

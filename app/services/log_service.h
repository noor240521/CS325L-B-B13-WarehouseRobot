#ifndef B13_LOG_SERVICE_H
#define B13_LOG_SERVICE_H

#include <QObject>
#include <QDateTime>
#include <QString>
#include <QVector>

struct LogEntry {
    QDateTime timestamp;
    QString module;    // System, Fleet, Path & Traffic, Inventory, Charging
    QString level;     // INFO, SUCCESS, WARN, ERROR
    QString message;
};

class LogService : public QObject {
    Q_OBJECT
public:
    explicit LogService(QObject *parent = nullptr);

    void log(const QString &module, const QString &level, const QString &message);
    void info(const QString &module, const QString &message)    { log(module, "INFO", message); }
    void success(const QString &module, const QString &message) { log(module, "SUCCESS", message); }
    void warn(const QString &module, const QString &message)    { log(module, "WARN", message); }
    void error(const QString &module, const QString &message)   { log(module, "ERROR", message); }

    const QVector<LogEntry> &entries() const { return m_entries; }
    void clear();

signals:
    void entryAdded(const LogEntry &entry);
    void cleared();

private:
    QVector<LogEntry> m_entries;
    static constexpr int MAX_ENTRIES = 1000;
};

#endif // B13_LOG_SERVICE_H

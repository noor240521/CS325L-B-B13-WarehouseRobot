#include "log_service.h"

LogService::LogService(QObject *parent) : QObject(parent) {}

void LogService::log(const QString &module, const QString &level, const QString &message) {
    LogEntry entry;
    entry.timestamp = QDateTime::currentDateTime();
    entry.module = module;
    entry.level = level;
    entry.message = message;

    m_entries.append(entry);
    if (m_entries.size() > MAX_ENTRIES) {
        m_entries.removeFirst();
    }
    emit entryAdded(entry);
}

void LogService::clear() {
    m_entries.clear();
    emit cleared();
}

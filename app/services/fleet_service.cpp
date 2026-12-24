#include "fleet_service.h"
#include "log_service.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <signal.h>

FleetService::FleetService(LogService *logger, QObject *parent)
    : QObject(parent), m_logger(logger), m_process(new QProcess(this)) {
    m_orders.reserve(TOTAL_ORDERS);
    resetOrders();

    connect(m_process, &QProcess::readyReadStandardOutput, this, &FleetService::handleOutput);
    connect(m_process, &QProcess::readyReadStandardError, this, [this]() {
        const QString err = QString::fromLocal8Bit(m_process->readAllStandardError()).trimmed();
        if (!err.isEmpty()) {
            emit consoleLine("[stderr] " + err);
            if (m_logger) m_logger->warn("Fleet", "stderr: " + err);
        }
    });

    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        if (!m_pendingOutput.trimmed().isEmpty()) {
            parseLine(m_pendingOutput.trimmed());
            m_pendingOutput.clear();
        }
        if (exitStatus == QProcess::NormalExit && exitCode == 0) {
            setStatus("Completed", "success");
            if (m_logger) m_logger->success("Fleet", "fleet_controller exited cleanly (code 0).");
        } else {
            setStatus("Stopped", "error");
            if (m_logger) {
                m_logger->warn("Fleet", QString("fleet_controller exited with code %1.").arg(exitCode));
            }
        }
        emit runningChanged(false);
        emit stateChanged();
    });

    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            setStatus("Start Failed", "error");
            const QString msg = "Could not start fleet_controller: " + m_process->errorString();
            emit consoleLine(msg);
            if (m_logger) m_logger->error("Fleet", msg);
            emit runningChanged(false);
            emit stateChanged();
        }
    });
}

FleetService::~FleetService() {
    if (isRunning()) {
        ::kill(static_cast<pid_t>(m_process->processId()), SIGINT);
        if (!m_process->waitForFinished(3000)) {
            m_process->kill();
            m_process->waitForFinished(1000);
        }
    }
}

QString FleetService::workingDir() const {
    return QDir(QCoreApplication::applicationDirPath() + "/../module1-249589").absolutePath();
}

QString FleetService::executablePath() const {
    return QDir(workingDir()).filePath("fleet_controller");
}

bool FleetService::executableExists() const {
    return QFileInfo(executablePath()).isExecutable();
}

bool FleetService::robotExecutableExists() const {
    return QFileInfo(QDir(workingDir()).filePath("robot")).isExecutable();
}

bool FleetService::isRunning() const {
    return m_process->state() != QProcess::NotRunning;
}

qint64 FleetService::controllerPid() const {
    return isRunning() ? m_process->processId() : 0;
}

int FleetService::waitingCount() const {
    int c = 0;
    for (const auto &o : m_orders) if (o.state == "Waiting") c++;
    return c;
}

int FleetService::workingCount() const {
    int c = 0;
    for (const auto &o : m_orders) if (o.state == "Working") c++;
    return c;
}

int FleetService::doneCount() const {
    int c = 0;
    for (const auto &o : m_orders) if (o.state == "Done") c++;
    return c;
}

int FleetService::issueCount() const {
    int c = 0;
    for (const auto &o : m_orders) {
        if (o.state == "Restarted" || o.state == "Stopped") c++;
    }
    return c;
}

void FleetService::resetOrders() {
    m_orders.clear();
    for (int i = 1; i <= TOTAL_ORDERS; i++) {
        FleetOrderState o;
        o.orderId = i;
        o.zone = (i % 2 == 1) ? "A" : "B"; // Matches fleet_controller::zoneOf(order)
        o.state = "Waiting";
        o.step = 0;
        o.lastPid = 0;
        m_orders.append(o);
    }
    m_zoneAStopped = false;
    m_zoneBStopped = false;
}

void FleetService::setStatus(const QString &text, const QString &kind) {
    m_statusText = text;
    m_statusKind = kind;
}

bool FleetService::startOrders() {
    if (isRunning()) {
        if (m_logger) m_logger->warn("Fleet", "fleet_controller is already running.");
        return false;
    }
    if (!executableExists()) {
        setStatus("Missing Binary", "error");
        const QString msg = "Missing executable: " + executablePath();
        emit consoleLine(msg);
        if (m_logger) m_logger->error("Fleet", msg);
        emit stateChanged();
        return false;
    }
    if (!robotExecutableExists()) {
        setStatus("Missing Robot", "error");
        const QString msg = "Missing worker executable: " + QDir(workingDir()).filePath("robot");
        emit consoleLine(msg);
        if (m_logger) m_logger->error("Fleet", msg);
        emit stateChanged();
        return false;
    }

    resetOrders();
    m_pendingOutput.clear();
    m_process->setWorkingDirectory(workingDir());
    m_process->start(executablePath(), QStringList());

    if (!m_process->waitForStarted(3000)) {
        setStatus("Start Failed", "error");
        emit stateChanged();
        return false;
    }

    setStatus("Running", "running");
    const QString msg = QString("Started fleet_controller (PID %1) in %2.")
                            .arg(m_process->processId()).arg(workingDir());
    emit consoleLine(msg);
    if (m_logger) m_logger->success("Fleet", msg);
    emit runningChanged(true);
    emit stateChanged();
    return true;
}

void FleetService::shutdownController() {
    if (!isRunning()) return;
    ::kill(static_cast<pid_t>(m_process->processId()), SIGINT);
    setStatus("Stopping...", "warn");
    if (m_logger) m_logger->info("Fleet", "Sent SIGINT to fleet_controller for clean shutdown.");
    emit stateChanged();
}

void FleetService::sendCommand(const QByteArray &cmd, const QString &description) {
    if (!isRunning()) {
        if (m_logger) m_logger->warn("Fleet", "Cannot send command — controller is not running.");
        return;
    }
    m_process->write(cmd);
    if (m_logger) m_logger->info("Fleet", description);
}

void FleetService::emergencyStopAll() {
    sendCommand("ESTOP\n", "Sent ESTOP command to stop all zones (SIGSTOP).");
}

void FleetService::resumeAll() {
    sendCommand("RESUME\n", "Sent RESUME command to continue all zones (SIGCONT).");
}

void FleetService::stopZone(char zoneLetter) {
    const QByteArray cmd = QString("ZSTOP %1\n").arg(zoneLetter).toLatin1();
    sendCommand(cmd, QString("Sent ZSTOP %1 command (SIGSTOP process group).").arg(zoneLetter));
}

void FleetService::resumeZone(char zoneLetter) {
    const QByteArray cmd = QString("ZRESUME %1\n").arg(zoneLetter).toLatin1();
    sendCommand(cmd, QString("Sent ZRESUME %1 command (SIGCONT process group).").arg(zoneLetter));
}

void FleetService::handleOutput() {
    m_pendingOutput += QString::fromLocal8Bit(m_process->readAllStandardOutput());
    int cut = m_pendingOutput.lastIndexOf('\n');
    if (cut == -1) return;

    const QString complete = m_pendingOutput.left(cut);
    m_pendingOutput = m_pendingOutput.mid(cut + 1);

    const QStringList lines = complete.split('\n', Qt::KeepEmptyParts);
    bool changed = false;
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty()) continue;
        emit consoleLine(line);
        parseLine(line);
        changed = true;
    }
    if (changed) emit stateChanged();
}

void FleetService::parseLine(const QString &line) {
    static const QRegularExpression rxAssigned(R"(order\s+(\d+)\s+given to a robot)");
    static const QRegularExpression rxStep(R"(Robot\s+(\d+)\s+step\s+(\d+))");
    static const QRegularExpression rxReaped(R"(Reaped robot for order\s+(\d+)\s+\(pid\s+(\d+)\))");
    static const QRegularExpression rxKilled(R"(Robot for order\s+(\d+)\s+was killed)");
    static const QRegularExpression rxOrderState(R"(STATE\|ORDER\|(\d+)\|(\w+))");
    static const QRegularExpression rxZoneState(R"(STATE\|ZONE\|(\w)\|(\w+))");

    QRegularExpressionMatch m;

    if ((m = rxAssigned.match(line)).hasMatch()) {
        int id = m.captured(1).toInt();
        if (id >= 1 && id <= TOTAL_ORDERS) {
            m_orders[id - 1].state = "Working";
            if (m_logger) m_logger->info("Fleet", QString("Order #%1 assigned to robot in Zone %2.").arg(id).arg(m_orders[id - 1].zone));
        }
        return;
    }

    if ((m = rxStep.match(line)).hasMatch()) {
        int id = m.captured(1).toInt();
        int step = m.captured(2).toInt();
        if (id >= 1 && id <= TOTAL_ORDERS) {
            m_orders[id - 1].step = qBound(0, step, MAX_STEPS);
        }
        return;
    }

    if ((m = rxReaped.match(line)).hasMatch()) {
        int id = m.captured(1).toInt();
        qint64 pid = m.captured(2).toLongLong();
        if (id >= 1 && id <= TOTAL_ORDERS) {
            m_orders[id - 1].state = "Done";
            m_orders[id - 1].step = MAX_STEPS;
            m_orders[id - 1].lastPid = pid;
            if (m_logger) m_logger->success("Fleet", QString("Order #%1 completed and reaped (PID %2).").arg(id).arg(pid));
        }
        return;
    }

    if ((m = rxKilled.match(line)).hasMatch()) {
        int id = m.captured(1).toInt();
        if (id >= 1 && id <= TOTAL_ORDERS) {
            m_orders[id - 1].state = "Restarted";
            if (m_logger) m_logger->warn("Fleet", QString("Robot for Order #%1 was killed — restarting.").arg(id));
        }
        return;
    }

    if ((m = rxOrderState.match(line)).hasMatch()) {
        int id = m.captured(1).toInt();
        QString st = m.captured(2);
        if (id >= 1 && id <= TOTAL_ORDERS) {
            m_orders[id - 1].state = (st == "STOPPED") ? "Stopped" : "Working";
        }
        return;
    }

    if ((m = rxZoneState.match(line)).hasMatch()) {
        QString z = m.captured(1);
        bool stopped = (m.captured(2) == "STOPPED");
        if (z == "A") m_zoneAStopped = stopped;
        else if (z == "B") m_zoneBStopped = stopped;
        if (m_logger) {
            m_logger->log("Fleet", stopped ? "WARN" : "INFO",
                          QString("Zone %1 is now %2.").arg(z, stopped ? "STOPPED" : "RUNNING"));
        }
        return;
    }
}

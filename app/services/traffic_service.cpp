#include "traffic_service.h"
#include "log_service.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <signal.h>

TrafficService::TrafficService(LogService *logger, QObject *parent)
    : QObject(parent), m_logger(logger), m_process(new QProcess(this)) {
    m_route.append(QPoint(0, 0));

    connect(m_process, &QProcess::readyReadStandardOutput, this, &TrafficService::handleOutput);
    connect(m_process, &QProcess::readyReadStandardError, this, [this]() {
        const QString err = QString::fromLocal8Bit(m_process->readAllStandardError()).trimmed();
        if (!err.isEmpty()) {
            emit consoleLine("[stderr] " + err);
            if (m_logger) m_logger->warn("Path & Traffic", "stderr: " + err);
        }
    });

    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int code, QProcess::ExitStatus status) {
        if (!m_outputBuffer.trimmed().isEmpty()) {
            parseLine(m_outputBuffer.trimmed());
            m_outputBuffer.clear();
        }
        m_trafficManagerPid = -1;
        m_emergencyStopped = false;
        m_zone1Stopped = false;
        m_zone2Stopped = false;

        if (status == QProcess::NormalExit && code == 0) {
            if (m_routeLoaded && m_robot1Step == m_route.size() - 1 && m_robot2Step == m_route.size() - 1) {
                setStatus("Completed", "success");
            } else {
                setStatus("Finished", "success");
            }
            if (m_logger) m_logger->success("Path & Traffic", "process_manager finished cleanly (code 0).");
        } else {
            setStatus("Stopped", "warn");
            if (m_logger) {
                m_logger->warn("Path & Traffic", QString("process_manager exited with code %1.").arg(code));
            }
        }
        emit runningChanged(false);
        emit stateChanged();
    });

    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            setStatus("Start Failed", "error");
            const QString msg = "Could not start process_manager: " + m_process->errorString();
            emit consoleLine(msg);
            if (m_logger) m_logger->error("Path & Traffic", msg);
            emit runningChanged(false);
            emit stateChanged();
        }
    });
}

TrafficService::~TrafficService() {
    stopBackend();
}

QString TrafficService::workingDir() const {
    return QDir(QCoreApplication::applicationDirPath() + "/../module2-249580").absolutePath();
}

QString TrafficService::processManagerPath() const {
    return QDir(workingDir()).filePath("build/process_manager");
}

QString TrafficService::routePlannerPath() const {
    return QDir(workingDir()).filePath("build/route_planner");
}

QString TrafficService::trafficManagerPath() const {
    return QDir(workingDir()).filePath("build/traffic_manager");
}

bool TrafficService::binariesExist() const {
    return QFileInfo(processManagerPath()).isExecutable()
        && QFileInfo(routePlannerPath()).isExecutable()
        && QFileInfo(trafficManagerPath()).isExecutable();
}

bool TrafficService::isRunning() const {
    return m_process->state() != QProcess::NotRunning;
}

QPoint TrafficService::robot1Pos() const {
    if (m_route.isEmpty()) return QPoint(0, 0);
    return m_route[qBound(0, m_robot1Step, m_route.size() - 1)];
}

QPoint TrafficService::robot2Pos() const {
    if (m_route.isEmpty()) return QPoint(0, 0);
    return m_route[qBound(0, m_robot2Step, m_route.size() - 1)];
}

void TrafficService::setStatus(const QString &text, const QString &kind) {
    m_statusText = text;
    m_statusKind = kind;
}

bool TrafficService::startBackend(int startRow, int startCol, int goalRow, int goalCol, int algorithmChoice) {
    if (m_emergencyStopped) {
        if (m_logger) m_logger->warn("Path & Traffic", "Emergency stop is active. Resume or reset first.");
        return false;
    }
    if (isRunning()) {
        if (m_logger) m_logger->warn("Path & Traffic", "process_manager is already running.");
        return false;
    }
    if (!binariesExist()) {
        setStatus("Missing Binary", "error");
        const QString msg = "One or more Module 2 executables are missing in " + QDir(workingDir()).filePath("build");
        emit consoleLine(msg);
        if (m_logger) m_logger->error("Path & Traffic", msg);
        emit stateChanged();
        return false;
    }

    m_robot1Step = 0;
    m_robot2Step = 0;
    m_trafficManagerPid = -1;
    m_outputBuffer.clear();
    m_awaitingRouteLine = false;
    m_routeLoaded = false;
    m_zone1Stopped = false;
    m_zone2Stopped = false;

    m_process->setWorkingDirectory(workingDir());
    m_process->start("./build/process_manager", QStringList());

    if (!m_process->waitForStarted(3000)) {
        setStatus("Start Failed", "error");
        emit stateChanged();
        return false;
    }

    const int algo = (algorithmChoice == 2) ? 2 : 1; // 1 = BFS, 2 = A*
    const QByteArray input = QString("%1 %2\n%3 %4\n%5\n")
                                 .arg(startRow).arg(startCol)
                                 .arg(goalRow).arg(goalCol)
                                 .arg(algo)
                                 .toLatin1();

    if (m_process->write(input) == -1) {
        setStatus("Input Failed", "error");
        m_process->kill();
        if (m_logger) m_logger->error("Path & Traffic", "Failed to send planner input to process_manager.");
        emit stateChanged();
        return false;
    }
    m_process->closeWriteChannel();

    setStatus("Planning Route", "running");
    const QString algoName = (algo == 2) ? "A*" : "BFS";
    const QString msg = QString("Started process_manager (PID %1) — %2 from (%3,%4) to (%5,%6).")
                            .arg(m_process->processId()).arg(algoName)
                            .arg(startRow).arg(startCol).arg(goalRow).arg(goalCol);
    emit consoleLine(msg);
    if (m_logger) m_logger->success("Path & Traffic", msg);
    emit runningChanged(true);
    emit stateChanged();
    return true;
}

void TrafficService::stopBackend() {
    if (!isRunning()) return;

    if (m_trafficManagerPid > 0) {
        ::killpg(static_cast<pid_t>(m_trafficManagerPid), SIGCONT);
        ::kill(static_cast<pid_t>(m_trafficManagerPid), SIGINT);
    }
    ::kill(static_cast<pid_t>(m_process->processId()), SIGINT);

    if (!m_process->waitForFinished(3000)) {
        if (m_trafficManagerPid > 0) {
            ::killpg(static_cast<pid_t>(m_trafficManagerPid), SIGKILL);
        }
        m_process->kill();
        m_process->waitForFinished(1000);
    }
    m_trafficManagerPid = -1;
    m_emergencyStopped = false;
    m_zone1Stopped = false;
    m_zone2Stopped = false;
}

void TrafficService::resetView() {
    if (isRunning()) {
        stopBackend();
    }
    m_robot1Step = 0;
    m_robot2Step = 0;
    m_emergencyStopped = false;
    m_zone1Stopped = false;
    m_zone2Stopped = false;
    m_routeLoaded = false;
    m_route = {QPoint(0, 0)};
    setStatus("Ready", "ready");
    if (m_logger) m_logger->info("Path & Traffic", "Route view reset.");
    emit stateChanged();
}

void TrafficService::pauseRobots() {
    if (m_trafficManagerPid <= 0 || !isRunning()) {
        if (m_logger) m_logger->warn("Path & Traffic", "Cannot pause: backend is not running.");
        return;
    }
    if (::kill(static_cast<pid_t>(m_trafficManagerPid), SIGUSR1) == -1) {
        if (m_logger) m_logger->error("Path & Traffic", "Failed to send SIGUSR1 pause signal.");
        return;
    }
    setStatus("Paused", "warn");
    if (m_logger) m_logger->warn("Path & Traffic", "Sent SIGUSR1 (pause) to Traffic Manager.");
    emit stateChanged();
}

void TrafficService::resumeRobots() {
    if (m_trafficManagerPid <= 0 || !isRunning()) {
        if (m_logger) m_logger->warn("Path & Traffic", "Cannot resume: backend is not running.");
        return;
    }
    if (m_emergencyStopped) {
        if (::killpg(static_cast<pid_t>(m_trafficManagerPid), SIGCONT) == -1) {
            if (m_logger) m_logger->error("Path & Traffic", "Failed to send SIGCONT to Traffic Manager group.");
            return;
        }
        m_emergencyStopped = false;
        ::kill(static_cast<pid_t>(m_trafficManagerPid), SIGUSR2);
        if (m_logger) m_logger->success("Path & Traffic", "Emergency stop cleared (SIGCONT + SIGUSR2).");
    } else {
        if (::kill(static_cast<pid_t>(m_trafficManagerPid), SIGUSR2) == -1) {
            if (m_logger) m_logger->error("Path & Traffic", "Failed to send SIGUSR2 resume signal.");
            return;
        }
        if (m_logger) m_logger->success("Path & Traffic", "Sent SIGUSR2 (resume) to Traffic Manager.");
    }
    setStatus("Running", "running");
    emit stateChanged();
}

void TrafficService::emergencyStop() {
    if (m_trafficManagerPid <= 0 || !isRunning()) {
        if (m_logger) m_logger->warn("Path & Traffic", "Cannot emergency stop: backend is not running.");
        return;
    }
    if (::killpg(static_cast<pid_t>(m_trafficManagerPid), SIGSTOP) == -1) {
        if (m_logger) m_logger->error("Path & Traffic", "Failed to send SIGSTOP to Traffic Manager group.");
        return;
    }
    m_emergencyStopped = true;
    setStatus("E-STOP", "error");
    if (m_logger) m_logger->error("Path & Traffic", "EMERGENCY STOP: SIGSTOP sent to Traffic Manager process group.");
    emit stateChanged();
}

void TrafficService::controlZone(int zoneIndex, bool pause) {
    if (m_trafficManagerPid <= 0 || !isRunning()) {
        if (m_logger) m_logger->warn("Path & Traffic", "Cannot control zone: backend is not running.");
        return;
    }
    if (m_emergencyStopped) {
        if (m_logger) m_logger->warn("Path & Traffic", "Release Emergency Stop before controlling zones.");
        return;
    }
    int sig = (zoneIndex == 0)
        ? (pause ? SIGRTMIN : SIGRTMIN + 1)
        : (pause ? SIGRTMIN + 2 : SIGRTMIN + 3);

    if (::kill(static_cast<pid_t>(m_trafficManagerPid), sig) == -1) {
        if (m_logger) m_logger->error("Path & Traffic", QString("Zone %1 signal failed.").arg(zoneIndex + 1));
        return;
    }
    if (zoneIndex == 0) m_zone1Stopped = pause;
    else m_zone2Stopped = pause;

    if (m_logger) {
        m_logger->log("Path & Traffic", pause ? "WARN" : "INFO",
                      QString("Zone %1 %2 signal sent.").arg(zoneIndex + 1).arg(pause ? "STOP" : "RESUME"));
    }
    emit stateChanged();
}

void TrafficService::handleOutput() {
    m_outputBuffer += QString::fromLocal8Bit(m_process->readAllStandardOutput());
    while (m_outputBuffer.contains('\n')) {
        int end = m_outputBuffer.indexOf('\n');
        const QString line = m_outputBuffer.left(end).trimmed();
        m_outputBuffer.remove(0, end + 1);
        if (!line.isEmpty()) {
            emit consoleLine(line);
            parseLine(line);
        }
    }
}

void TrafficService::parseLine(const QString &line) {
    static const QRegularExpression rxPid(R"(Traffic Manager PID:\s*(\d+))");
    static const QRegularExpression rxCoord(R"(\((\d+),(\d+)\))");
    static const QRegularExpression rxMove(R"(Zone\s+\d+:\s+Robot\s+(\d+)\s+moving to\s+\((\d+),(\d+)\))");

    QRegularExpressionMatch m;
    if ((m = rxPid.match(line)).hasMatch()) {
        m_trafficManagerPid = m.captured(1).toLongLong();
        if (m_logger) {
            m_logger->info("Path & Traffic", QString("Traffic Manager connected (PID %1).").arg(m_trafficManagerPid));
        }
        emit stateChanged();
        return;
    }

    if (line.contains("Received cells:")) {
        m_awaitingRouteLine = true;
        return;
    }

    if (m_awaitingRouteLine && !m_routeLoaded) {
        QVector<QPoint> received;
        auto it = rxCoord.globalMatch(line);
        while (it.hasNext()) {
            auto match = it.next();
            int row = match.captured(1).toInt();
            int col = match.captured(2).toInt();
            received.append(QPoint(col, row)); // x = col, y = row
        }
        if (!received.isEmpty()) {
            m_route = received;
            m_robot1Step = 0;
            m_robot2Step = 0;
            m_routeLoaded = true;
            m_awaitingRouteLine = false;
            setStatus("Running", "running");
            if (m_logger) {
                m_logger->success("Path & Traffic", QString("Route received from route_planner (%1 waypoints).").arg(received.size()));
            }
            emit stateChanged();
        }
        return;
    }

    if ((m = rxMove.match(line)).hasMatch() && m_routeLoaded) {
        int robotId = m.captured(1).toInt();
        int row = m.captured(2).toInt();
        int col = m.captured(3).toInt();
        QPoint pos(col, row);
        for (int i = 0; i < m_route.size(); i++) {
            if (m_route[i] == pos) {
                if (robotId == 1) m_robot1Step = i;
                else if (robotId == 2) m_robot2Step = i;
                break;
            }
        }
        if (m_robot1Step == m_route.size() - 1 && m_robot2Step == m_route.size() - 1) {
            setStatus("Completed", "success");
        }
        emit stateChanged();
    }
}

#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QProgressBar>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QProcess>
#include <QRegularExpression>
#include <QDir>
#include <QCoreApplication>
#include <signal.h>
#include <sys/types.h>
#include <QDateTime>
#include <QPlainTextEdit>
#include <QSizePolicy>
#include <QFont>
#include <QColor>
#include <QVector>
#include <QPoint>
#include <QPaintEvent>
#include <QScrollArea>

const QString BG       = "#0B1422";
const QString PANEL    = "#142236";
const QString PANEL2   = "#192B42";
const QString NAVY     = "#203750";
const QString GREEN    = "#16C995";
const QString WHITE    = "#F2F6FA";
const QString MUTED    = "#91A3B8";
const QString RED      = "#E44F61";
const QString BORDER   = "#263A52";
const QString CYAN     = "#55BCE0";

QLabel *makeLabel(QString value, int size, QString color,
                  bool bold = false)
{
    QLabel *label = new QLabel(value);
    QFont font("DejaVu Sans", size);
    font.setBold(bold);
    label->setFont(font);
    label->setStyleSheet(
        "color:" + color + "; background:transparent; border:none;");
    return label;
}

QFrame *makeCard(QString background = PANEL)
{
    QFrame *frame = new QFrame;
    frame->setStyleSheet(
        "QFrame {"
        "background:" + background + ";"
        "border:1px solid " + BORDER + ";"
        "border-radius:13px;"
        "}"
    );
    return frame;
}

QPushButton *makeButton(QString caption, QString background,
                        QString foreground = WHITE)
{
    QPushButton *button = new QPushButton(caption);
    button->setMinimumHeight(41);
    button->setMaximumHeight(45);
    button->setSizePolicy(QSizePolicy::Expanding,
                          QSizePolicy::Fixed);
    button->setCursor(Qt::PointingHandCursor);
    button->setFont(QFont("DejaVu Sans", 9, QFont::Bold));

    button->setStyleSheet(
        "QPushButton {"
        "background:" + background + ";"
        "color:" + foreground + ";"
        "border:1px solid transparent;"
        "border-radius:8px;"
        "padding:8px 12px;"
        "text-align:left;"
        "}"
        "QPushButton:hover {"
        "border:1px solid #FFFFFF;"
        "}"
        "QPushButton:pressed {"
        "background:#30445C;"
        "}"
    );

    return button;
}

class WarehouseMap : public QWidget
{
public:
    int robotStep = 0;
    int robot2Step = 0;

    QVector<QPoint> route = {
        {0,0}
    };

    WarehouseMap(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumSize(400,350);
        setSizePolicy(QSizePolicy::Expanding,
                      QSizePolicy::Expanding);
    }

    void setStep(int value)
    {
        robotStep = qBound(0,value,route.size()-1);
        update();
    }

    void setRobotSteps(int first, int second)
    {
        if (route.isEmpty()) return;

        robotStep = qBound(0, first, route.size()-1);
        robot2Step = qBound(0, second, route.size()-1);
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        p.fillRect(rect(),QColor("#101C2C"));

        const int cols = 10;
        const int rows = 10;

        int cellH = qMin((height()-85)/rows,70);
        int cellW = qMin((width()-100)/cols,cellH*14/10);

        cellH = qMax(25,cellH);
        cellW = qMax(30,cellW);

        int gridW = cellW*cols;
        int gridH = cellH*rows;

        int startX = (width()-gridW)/2;
        int startY = (height()-gridH)/2;

        // Column coordinates
        p.setFont(QFont("DejaVu Sans",9,QFont::Bold));
        p.setPen(QColor("#91A3B8"));

        for(int c=0;c<cols;c++)
            p.drawText(startX+c*cellW,startY-13,
                       cellW,16,Qt::AlignCenter,
                       QString::number(c+1));

        // Row coordinates
        for(int r=0;r<rows;r++)
            p.drawText(startX-27,startY+r*cellH,
                       20,cellH,Qt::AlignCenter,
                       QString::number(r+1));

        // Grid cells
        for(int r=0;r<rows;r++)
        {
            for(int c=0;c<cols;c++)
            {
                QRect box(startX+c*cellW+2,
                          startY+r*cellH+2,
                          cellW-4,cellH-4);

                p.setPen(QPen(QColor("#293B51"),1));
                p.setBrush(QColor("#192A3E"));
                p.drawRoundedRect(box,5,5);
            }
        }

        // Storage rack positions
        QVector<QPoint> shelves = {
            {1,1},{2,1},{6,1},{7,1},
            {4,2},
            {0,3},{1,3},{4,3},{6,3},{7,3},{8,3},
            {1,5},{2,5},{3,5},{5,5},{6,5},{8,5},
            {1,7},{2,7},{4,7},{5,7},{7,7},{8,7},
            {4,9}
        };

        for(const QPoint &s:shelves)
        {
            QRect box(startX+s.x()*cellW+5,
                      startY+s.y()*cellH+5,
                      cellW-10,cellH-10);

            p.setPen(QPen(QColor("#53677E"),1));
            p.setBrush(QColor("#344A63"));
            p.drawRoundedRect(box,5,5);

            p.setPen(QColor("#D3DFEB"));
            p.setFont(QFont("DejaVu Sans",7,QFont::Bold));
            p.drawText(box,Qt::AlignCenter,"RACK");
        }

        // Planned route
        QPainterPath planned;

        for(int i=0;i<route.size();i++)
        {
            QPointF center(
                startX+route[i].x()*cellW+cellW/2.0,
                startY+route[i].y()*cellH+cellH/2.0);

            if(i==0) planned.moveTo(center);
            else planned.lineTo(center);
        }

        p.setPen(QPen(QColor("#426B79"),4,
                      Qt::DashLine,Qt::RoundCap,Qt::RoundJoin));
        p.drawPath(planned);

        // Completed route
        if(robotStep>0)
        {
            QPainterPath completed;

            for(int i=0;i<=robotStep;i++)
            {
                QPointF center(
                    startX+route[i].x()*cellW+cellW/2.0,
                    startY+route[i].y()*cellH+cellH/2.0);

                if(i==0) completed.moveTo(center);
                else completed.lineTo(center);
            }

            p.setPen(QPen(QColor("#16C995"),5,
                          Qt::SolidLine,Qt::RoundCap,
                          Qt::RoundJoin));
            p.drawPath(completed);
        }

        // Robot 1 and Robot 2 - separate backend positions.
        auto drawRobot = [&](int step, QColor color, QString label,
                             qreal horizontalOffset)
        {
            QPoint robot = route[step];

            QPointF center(
                startX + robot.x()*cellW + cellW/2.0
                    + horizontalOffset,
                startY + robot.y()*cellH + cellH/2.0);

            qreal radius = cellH*0.22;

            p.setPen(QPen(color.lighter(150), 3));
            p.setBrush(color);
            p.drawEllipse(center, radius, radius);

            p.setPen(QColor("#FFFFFF"));
            p.setFont(QFont("DejaVu Sans", 8, QFont::Bold));
            p.drawText(
                QRectF(center.x()-radius, center.y()-radius,
                       radius*2, radius*2),
                Qt::AlignCenter, label);
        };

        drawRobot(robotStep, QColor("#16C995"), "1",
                  -cellW*0.13);

        drawRobot(robot2Step, QColor("#55BCE0"), "2",
                  cellW*0.13);

        // Map footer
        p.setPen(QColor("#91A3B8"));
        p.setFont(QFont("DejaVu Sans",8));
        p.drawText(12,height()-12,
                   "WAREHOUSE GRID  |  10 COLUMNS x 10 ROWS");
    }
};

class PathTrafficWindow : public QMainWindow
{
    WarehouseMap *map;
    QTimer *timer;

    // Actual backend process and Traffic Manager process group.
    QProcess *backendProcess;
    qint64 trafficManagerPid = -1;
    QString backendOutputBuffer;
    bool awaitingRouteLine = false;
    bool backendRouteLoaded = false;

    QLabel *position;
    QLabel *status;
    QLabel *stepInfo;
    QLabel *routeStat;
    QLabel *activity;

    QProgressBar *progress;

    int currentStep = 0;
    int robot2Step = 0;
    bool emergencyStopped = false;

    QPushButton *startButton;
    QPushButton *pauseButton;
    QPushButton *resumeButton;
    QPushButton *resetButton;
    QPushButton *stopButton;

    QPushButton *zone1StopButton;
    QPushButton *zone1ResumeButton;
    QPushButton *zone2StopButton;
    QPushButton *zone2ResumeButton;

    void logActivity(QString message)
    {
        activity->setText(
            QDateTime::currentDateTime().toString("hh:mm:ss")
            + "   |   " + message);
    }

    void updateDisplay()
    {
        QPoint point = map->route[currentStep];

        position->setText(
            "X  " + QString::number(point.x()+1)
            + "       Y  " + QString::number(point.y()+1));

        int percent = currentStep*100/qMax(1,map->route.size()-1);

        progress->setValue(percent);

        stepInfo->setText(
            QString::number(currentStep) + " / "
            + QString::number(map->route.size()-1)
            + " WAYPOINTS");

        map->setRobotSteps(currentStep, robot2Step);

        if(currentStep==map->route.size()-1 &&
           robot2Step==map->route.size()-1)
            routeStat->setText("COMPLETED");
        else
            routeStat->setText("ACTIVE ROUTE");
    }

    void setStatus(QString value,QString color)
    {
        status->setText(value);
        status->setStyleSheet(
            "color:"+color+";background:transparent;"
            "border:none;font-weight:bold;");
    }

    void startRobot()
    {
        if (emergencyStopped)
        {
            logActivity("Emergency stop active. Reset required.");
            return;
        }

        if (backendProcess->state() != QProcess::NotRunning)
        {
            logActivity("Backend is already running.");
            return;
        }

        timer->stop();
        currentStep = 0;
        robot2Step = 0;
        map->setRobotSteps(0, 0);
        trafficManagerPid = -1;
        backendOutputBuffer.clear();
        awaitingRouteLine = false;
        backendRouteLoaded = false;

        backendProcess->setWorkingDirectory(QDir(QCoreApplication::applicationDirPath() + "/../module2-249580").absolutePath());
        backendProcess->start("./build/process_manager");

        if (!backendProcess->waitForStarted(3000))
        {
            setStatus("BACKEND START FAILED", RED);
            logActivity("Could not start Process Manager: "
                        + backendProcess->errorString());
            return;
        }

        QByteArray plannerInput = "0 0\n9 9\n1\n";

        if (backendProcess->write(plannerInput) == -1)
        {
            setStatus("INPUT FAILED", RED);
            logActivity("Could not send route planner input.");
            backendProcess->kill();
            return;
        }

        backendProcess->closeWriteChannel();

        setStatus("PLANNING ROUTE", CYAN);
        logActivity("Backend started. Requesting BFS route.");
    }

    void pauseRobot()
    {
        if(trafficManagerPid <= 0 || backendProcess->state() == QProcess::NotRunning)
        {
            logActivity("Cannot pause: backend is not running.");
            return;
        }

        if(::kill(static_cast<pid_t>(trafficManagerPid), SIGUSR1) == -1)
        {
            logActivity("Backend pause signal failed.");
            return;
        }

        timer->stop();
        setStatus("MOVEMENT PAUSED", "#E9B65C");
        logActivity("Pause signal sent to backend robots.");
    }

    void resumeRobot()
    {
        if(trafficManagerPid <= 0 || backendProcess->state() == QProcess::NotRunning)
        {
            logActivity("Cannot resume: backend is not running.");
            return;
        }

        if(emergencyStopped)
        {
            if(::killpg(static_cast<pid_t>(trafficManagerPid), SIGCONT) == -1)
            {
                logActivity("Emergency resume failed.");
                return;
            }

            emergencyStopped = false;

            // Clear any internal emergency pause that was active before SIGSTOP.
            ::kill(static_cast<pid_t>(trafficManagerPid), SIGUSR2);
            logActivity("Emergency stop released. Backend process group resumed.");
        }
        else
        {
            if(::kill(static_cast<pid_t>(trafficManagerPid), SIGUSR2) == -1)
            {
                logActivity("Backend resume signal failed.");
                return;
            }

            logActivity("Resume signal sent to backend robots.");
        }

        if(currentStep < map->route.size()-1)
        {
            // Movement now follows actual backend messages.
            setStatus("ROBOT RUNNING", GREEN);
        }
    }

    void resetRobot()
    {
        timer->stop();
        currentStep=0;
        emergencyStopped=false;

        updateDisplay();
        setStatus("READY FOR COMMAND",GREEN);
        logActivity("Route reset successfully.");
    }

    void emergencyStop()
    {
        if(trafficManagerPid <= 0 || backendProcess->state() == QProcess::NotRunning)
        {
            logActivity("Cannot emergency stop: backend is not running.");
            return;
        }

        if(::killpg(static_cast<pid_t>(trafficManagerPid), SIGSTOP) == -1)
        {
            logActivity("Emergency stop signal failed.");
            return;
        }

        timer->stop();
        emergencyStopped = true;

        setStatus("EMERGENCY STOP", RED);
        logActivity("EMERGENCY STOP: backend process group frozen.");
    }

    void controlZone(int zone, bool pause)
    {
        if (trafficManagerPid <= 0 ||
            backendProcess->state() == QProcess::NotRunning)
        {
            logActivity("Cannot control zone: backend is not running.");
            return;
        }

        if (emergencyStopped)
        {
            logActivity("Release Emergency Stop before controlling zones.");
            return;
        }

        int signalNumber;

        if (zone == 0)
            signalNumber = pause ? SIGRTMIN : SIGRTMIN + 1;
        else
            signalNumber = pause ? SIGRTMIN + 2 : SIGRTMIN + 3;

        if (::kill(static_cast<pid_t>(trafficManagerPid),
                   signalNumber) == -1)
        {
            logActivity("Zone " + QString::number(zone + 1)
                        + " control signal failed.");
            return;
        }

        QString action = pause ? "STOP" : "RESUME";

        logActivity("Zone " + QString::number(zone + 1)
                    + " " + action + " signal sent to backend.");
    }

    QFrame *makeStat(QString heading,QString value,
                     QString subtitle,QString accent)
    {
        QFrame *card=makeCard(PANEL);

        QVBoxLayout *layout=new QVBoxLayout(card);
        layout->setContentsMargins(14,9,14,9);
        layout->setSpacing(3);

        layout->addWidget(makeLabel(heading,8,MUTED,true));
        layout->addWidget(makeLabel(value,18,WHITE,true));
        layout->addWidget(makeLabel(subtitle,8,accent));

        return card;
    }

public:

    PathTrafficWindow(QWidget *parent = nullptr) : QMainWindow(parent)
    {
        setWindowTitle("B13 | Warehouse Operations Centre");
        resize(1600,790);
        setMinimumSize(1250,680);

        backendProcess = new QProcess(this);

        connect(backendProcess, &QProcess::readyReadStandardOutput,
                this, [this]()
        {
            backendOutputBuffer +=
                QString::fromLocal8Bit(
                    backendProcess->readAllStandardOutput());

            while (backendOutputBuffer.contains('\n'))
            {
                int lineEnd = backendOutputBuffer.indexOf('\n');
                QString line = backendOutputBuffer.left(lineEnd).trimmed();
                backendOutputBuffer.remove(0, lineEnd + 1);

                QRegularExpression pidRegex(
                    "Traffic Manager PID:\\s*(\\d+)");
                auto pidMatch = pidRegex.match(line);

                if (pidMatch.hasMatch())
                {
                    trafficManagerPid =
                        pidMatch.captured(1).toLongLong();

                    logActivity("Traffic Manager connected. PID: "
                                + QString::number(trafficManagerPid));
                }

                if (line.contains("Received cells:"))
                {
                    awaitingRouteLine = true;
                    continue;
                }

                if (awaitingRouteLine && !backendRouteLoaded)
                {
                    QRegularExpression coordinateRegex(
                        "\\((\\d+),(\\d+)\\)");

                    auto matches =
                        coordinateRegex.globalMatch(line);

                    QVector<QPoint> receivedRoute;

                    while (matches.hasNext())
                    {
                        auto match = matches.next();

                        int row = match.captured(1).toInt();
                        int column = match.captured(2).toInt();

                        receivedRoute.append(QPoint(column, row));
                    }

                    if (!receivedRoute.isEmpty())
                    {
                        map->route = receivedRoute;
                        currentStep = 0;
                        robot2Step = 0;
                        map->setRobotSteps(0, 0);
                        backendRouteLoaded = true;
                        awaitingRouteLine = false;

                        updateDisplay();

                        setStatus("ROUTE RECEIVED", GREEN);
                        logActivity(
                            "Backend route loaded. Waypoints: "
                            + QString::number(receivedRoute.size()));

                        // Movement now follows actual backend messages.
                    }
                }

                // Actual movement event from Traffic Manager:
                // Zone 0: Robot 1 moving to (row,column)
                // Zone 1: Robot 2 moving to (row,column)
                QRegularExpression movementRegex(
                    "Zone\\s+\\d+:\\s+Robot\\s+(\\d+)\\s+moving to\\s+\\((\\d+),(\\d+)\\)");

                auto movementMatch = movementRegex.match(line);

                if (movementMatch.hasMatch() && backendRouteLoaded)
                {
                    int robotId = movementMatch.captured(1).toInt();
                    int row = movementMatch.captured(2).toInt();
                    int column = movementMatch.captured(3).toInt();

                    QPoint backendPosition(column, row);

                    int matchedStep = -1;

                    for (int i = 0; i < map->route.size(); i++)
                    {
                        if (map->route[i] == backendPosition)
                        {
                            matchedStep = i;
                            break;
                        }
                    }

                    if (matchedStep >= 0)
                    {
                        if (robotId == 1)
                            currentStep = matchedStep;
                        else if (robotId == 2)
                            robot2Step = matchedStep;

                        updateDisplay();

                        logActivity(
                            "Robot " + QString::number(robotId)
                            + " actual position: ("
                            + QString::number(row) + ","
                            + QString::number(column) + ")");

                        if (currentStep == map->route.size()-1 &&
                            robot2Step == map->route.size()-1)
                        {
                            timer->stop();
                            setStatus("ROUTE COMPLETED", GREEN);
                            logActivity("Both robots reached destination.");
                        }
                    }
                }
            }
        });

        QWidget *central=new QWidget;
        central->setStyleSheet("background:"+BG+";");
        setCentralWidget(central);

        QVBoxLayout *root=new QVBoxLayout(central);
        root->setContentsMargins(20,15,20,14);
        root->setSpacing(10);

        // HEADER
        QHBoxLayout *header=new QHBoxLayout;

        QVBoxLayout *brand=new QVBoxLayout;
        brand->setSpacing(2);

        brand->addWidget(makeLabel(
            "WAREHOUSE OPERATIONS",23,WHITE,true));

        brand->addWidget(makeLabel(
            "AUTONOMOUS ROBOT CONTROL  /  NAVIGATION",
            9,MUTED,true));

        header->addLayout(brand);
        header->addStretch();

        QFrame *live=makeCard(PANEL2);
        QHBoxLayout *liveLayout=new QHBoxLayout(live);
        liveLayout->setContentsMargins(14,9,14,9);

        liveLayout->addWidget(makeLabel("●",14,GREEN,true));
        liveLayout->addWidget(
            makeLabel("SYSTEM ONLINE",10,WHITE,true));

        header->addWidget(live);
        root->addLayout(header);

        // STATISTICS
        QHBoxLayout *stats=new QHBoxLayout;
        stats->setSpacing(11);

        stats->addWidget(makeStat(
            "ROBOT IDENTIFICATION","R-01",
            "Autonomous unit",GREEN));

        stats->addWidget(makeStat(
            "OPERATION MODE","MANUAL",
            "Operator control",CYAN));

        stats->addWidget(makeStat(
            "ROUTE STATUS","READY",
            "Navigation prepared","#E9B65C"));

        stats->addWidget(makeStat(
            "BATTERY LEVEL","100%",
            "Power monitoring",GREEN));

        root->addLayout(stats);

        // MAIN WORKSPACE
        QHBoxLayout *mainArea=new QHBoxLayout;
        mainArea->setSpacing(12);

        // MAP PANEL
        QFrame *mapCard=makeCard(PANEL);

        QVBoxLayout *mapLayout=new QVBoxLayout(mapCard);
        mapLayout->setContentsMargins(15,13,15,11);
        mapLayout->setSpacing(8);

        QHBoxLayout *mapHeader=new QHBoxLayout;

        QVBoxLayout *mapTitle=new QVBoxLayout;
        mapTitle->setSpacing(2);

        mapTitle->addWidget(makeLabel(
            "WAREHOUSE NAVIGATION",15,WHITE,true));

        mapTitle->addWidget(makeLabel(
            "LIVE GRID  /  ROBOT POSITION  /  ROUTE TRACKING",
            8,MUTED));

        mapHeader->addLayout(mapTitle);
        mapHeader->addStretch();

        mapHeader->addWidget(makeLabel(
            "ZONE A  |  LEVEL 01",9,GREEN,true));

        mapLayout->addLayout(mapHeader);

        map=new WarehouseMap;
        mapLayout->addWidget(map,1);

        QHBoxLayout *legend=new QHBoxLayout;
        legend->setSpacing(16);

        legend->addWidget(makeLabel(
            "● ROBOT",9,GREEN,true));

        legend->addWidget(makeLabel(
            "━ COMPLETED",9,WHITE,true));

        legend->addWidget(makeLabel(
            "┄ PLANNED",9,CYAN,true));

        legend->addWidget(makeLabel(
            "■ STORAGE RACK",9,MUTED,true));

        legend->addStretch();
        mapLayout->addLayout(legend);

        mainArea->addWidget(mapCard,1);

        // COMMAND PANEL
        QFrame *commandCard=makeCard(PANEL);
        commandCard->setFixedWidth(315);

        QVBoxLayout *commandLayout=
            new QVBoxLayout(commandCard);

        commandLayout->setContentsMargins(13,12,13,12);
        commandLayout->setSpacing(6);

        commandLayout->addWidget(makeLabel(
            "COMMAND STATION",12,WHITE,true));

        QFrame *identity=makeCard(PANEL2);
        identity->setMinimumHeight(90);

        QVBoxLayout *identityLayout=new QVBoxLayout(identity);
        identityLayout->setContentsMargins(10,8,10,8);
        identityLayout->setSpacing(3);

        identityLayout->addWidget(makeLabel(
            "AUTONOMOUS MOBILE UNIT",8,MUTED,true));

        identityLayout->addWidget(makeLabel(
            "ROBOT R-01",17,GREEN,true));

        identityLayout->addWidget(makeLabel(
            "Warehouse navigation system",8,MUTED));

        commandLayout->addWidget(identity);

        commandLayout->addWidget(makeLabel(
            "LIVE ROBOT POSITION",8,MUTED,true));

        position=makeLabel("X  2       Y  2",18,WHITE,true);
        commandLayout->addWidget(position);

        commandLayout->addWidget(makeLabel(
            "ROUTE COMPLETION",8,MUTED,true));

        progress=new QProgressBar;
        progress->setRange(0,100);
        progress->setValue(0);
        progress->setTextVisible(false);
        progress->setFixedHeight(9);

        progress->setStyleSheet(
            "QProgressBar{background:#263A50;border:none;"
            "border-radius:4px;}"
            "QProgressBar::chunk{background:#16C995;"
            "border-radius:4px;}"
        );

        commandLayout->addWidget(progress);

        stepInfo=makeLabel("0 / 18 WAYPOINTS",8,MUTED,true);
        commandLayout->addWidget(stepInfo);
        routeStat = makeLabel("ACTIVE ROUTE", 8, GREEN, true);
commandLayout->addWidget(routeStat);  
        QFrame *separator=new QFrame;
        separator->setFixedHeight(1);
        separator->setStyleSheet("background:"+BORDER+";");
        commandLayout->addWidget(separator);

        commandLayout->addWidget(makeLabel(
            "MOVEMENT CONTROLS",8,MUTED,true));

        startButton=makeButton("▶   START ROBOT",GREEN);
        pauseButton=makeButton("Ⅱ   PAUSE ROBOT","#526B87");
        resumeButton=makeButton("▶   RESUME ROBOT","#247D9B");
        resetButton=makeButton("↻   RESET ROUTE","#DCE5ED",BG);
        stopButton=makeButton("■   EMERGENCY STOP",RED);

        commandLayout->addWidget(startButton);
        commandLayout->addWidget(pauseButton);
        commandLayout->addWidget(resumeButton);
        commandLayout->addWidget(resetButton);
        commandLayout->addWidget(stopButton);

        commandLayout->addWidget(makeLabel(
            "ZONE CONTROLS", 8, MUTED, true));

        zone1StopButton = makeButton("■   ZONE 1 STOP", "#A66A36");
        zone1ResumeButton = makeButton("▶   ZONE 1 RESUME", "#247D9B");
        zone2StopButton = makeButton("■   ZONE 2 STOP", "#A66A36");
        zone2ResumeButton = makeButton("▶   ZONE 2 RESUME", "#247D9B");

        commandLayout->addWidget(zone1StopButton);
        commandLayout->addWidget(zone1ResumeButton);
        commandLayout->addWidget(zone2StopButton);
        commandLayout->addWidget(zone2ResumeButton);

        commandLayout->addStretch(1);

        QFrame *statusBox=makeCard(PANEL2);
        QVBoxLayout *statusLayout=new QVBoxLayout(statusBox);
        statusLayout->setContentsMargins(10,7,10,7);
        statusLayout->setSpacing(2);

        statusLayout->addWidget(makeLabel(
            "CURRENT UNIT STATUS",8,MUTED,true));

        status=makeLabel("READY FOR COMMAND",9,GREEN,true);
        statusLayout->addWidget(status);

        commandLayout->addWidget(statusBox);

        mainArea->addWidget(commandCard,0);
        root->addLayout(mainArea,1);

        // ACTIVITY LOG
        QFrame *activityCard=makeCard(PANEL);

        QHBoxLayout *activityLayout=
            new QHBoxLayout(activityCard);

        activityLayout->setContentsMargins(13,8,13,8);
        activityLayout->setSpacing(12);

        activityLayout->addWidget(makeLabel(
            "ACTIVITY LOG",9,GREEN,true));

        QFrame *line=new QFrame;
        line->setFixedSize(1,25);
        line->setStyleSheet("background:"+BORDER+";");
        activityLayout->addWidget(line);

        activity=makeLabel(
            "System initialized. Awaiting robot command.",
            9,MUTED);

        activityLayout->addWidget(activity,1);

        activityLayout->addWidget(makeLabel(
            "B13  /  MEMOONA MODULE",8,MUTED,true));

        root->addWidget(activityCard);

        // Timer retained for safe pause/reset cleanup.
        // Robot movement is updated only from backend messages.
        timer = new QTimer(this);

        // BUTTON CONNECTIONS
        connect(startButton,&QPushButton::clicked,
                this,[this](){startRobot();});

        connect(pauseButton,&QPushButton::clicked,
                this,[this](){pauseRobot();});

        connect(resumeButton,&QPushButton::clicked,
                this,[this](){resumeRobot();});

        connect(resetButton,&QPushButton::clicked,
                this,[this](){resetRobot();});

        connect(stopButton,&QPushButton::clicked,
                this,[this](){emergencyStop();});

        connect(zone1StopButton, &QPushButton::clicked,
                this, [this](){controlZone(0, true);});

        connect(zone1ResumeButton, &QPushButton::clicked,
                this, [this](){controlZone(0, false);});

        connect(zone2StopButton, &QPushButton::clicked,
                this, [this](){controlZone(1, true);});

        connect(zone2ResumeButton, &QPushButton::clicked,
                this, [this](){controlZone(1, false);});

        updateDisplay();
    }
};




QWidget *createPathTrafficTab(QWidget *parent)
{
    return new PathTrafficWindow(parent);
}

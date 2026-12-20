
#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QProgressBar>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QDateTime>
#include <QPlainTextEdit>
#include <QSizePolicy>
#include <QFont>
#include <QLinearGradient>
#include <QPen>
#include <QBrush>
#include <QColor>
#include <QVector>
#include <QPointF>

const QString NAVY = "#14243A";
const QString DARK = "#20334B";
const QString GREEN = "#13A879";
const QString LIGHT = "#F3F6F8";
const QString MUTED = "#8190A1";
const QString WHITE = "#FFFFFF";
const QString RED = "#D94B55";

QLabel *makeLabel(QString value, int size, QString color,
                  bool bold = false)
{
    QLabel *label = new QLabel(value);
    QFont font("Arial", size);
    font.setBold(bold);
    label->setFont(font);
    label->setStyleSheet("color:" + color + "; background:transparent;");
    return label;
}

QFrame *makeCard(QString background = WHITE)
{
    QFrame *frame = new QFrame;
    frame->setStyleSheet(
        "QFrame {"
        "background:" + background + ";"
        "border:1px solid #E5EAF0;"
        "border-radius:14px;"
        "}"
    );
    return frame;
}

QPushButton *makeButton(QString text, QString background,
                        QString foreground = WHITE)
{
    QPushButton *button = new QPushButton(text);
    button->setMinimumHeight(47);
    button->setCursor(Qt::PointingHandCursor);
    button->setFont(QFont("Arial", 10, QFont::Bold));
    button->setStyleSheet(
        "QPushButton {"
        "background:" + background + ";"
        "color:" + foreground + ";"
        "border:none;"
        "border-radius:9px;"
        "padding:10px 14px;"
        "text-align:left;"
        "}"
        "QPushButton:hover {"
        "background:" + background + ";"
        "border:2px solid rgba(255,255,255,90);"
        "}"
        "QPushButton:pressed {"
        "padding-top:12px;"
        "}"
    );
    return button;
}

class WarehouseMap : public QWidget
{
public:
    int robotStep = 0;
    bool running = false;

    QVector<QPoint> route = {
        {1,1},{2,1},{3,1},{3,2},{3,3},
        {4,3},{5,3},{6,3},{6,4},{6,5},
        {7,5},{8,5},{9,5},{9,4},{9,3},
        {10,3},{10,2},{10,1},{11,1}
    };

    WarehouseMap(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumSize(400, 350);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setStyleSheet("background:#FBFCFD; border-radius:10px;");
    }

    void setStep(int value)
    {
        robotStep = qBound(0, value, route.size() - 1);
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        p.fillRect(rect(), QColor("#FBFCFD"));

        const int cols = 12;
        const int rows = 8;

        int left = 35;
        int top = 25;
        int availableW = width() - 70;
        int availableH = height() - 65;

        int cell = qMin(availableW / cols, availableH / rows);
        cell = qMax(20, cell);

        int gridW = cell * cols;
        int gridH = cell * rows;

        int startX = (width() - gridW) / 2;
        int startY = (height() - gridH) / 2 + 5;

        p.setPen(QColor("#9AA8B7"));
        p.setFont(QFont("Arial", 8, QFont::Bold));

        for (int c = 0; c < cols; c++)
            p.drawText(startX + c * cell, startY - 10,
                       cell, 15, Qt::AlignCenter, QString::number(c + 1));

        for (int r = 0; r < rows; r++)
            p.drawText(startX - 24, startY + r * cell,
                       18, cell, Qt::AlignCenter, QString::number(r + 1));

        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                QRect box(startX + c * cell + 2,
                          startY + r * cell + 2,
                          cell - 4, cell - 4);

                p.setPen(QPen(QColor("#E4EAF0"), 1));
                p.setBrush(QColor("#F5F8FA"));
                p.drawRoundedRect(box, 5, 5);
            }
        }

        QVector<QPoint> shelves = {
            {1,2},{1,3},{1,4},
            {4,1},{4,2},{4,5},{4,6},
            {7,1},{7,2},{7,3},
            {8,6},{8,7},
            {10,5},{10,6}
        };

        for (const QPoint &s : shelves)
        {
            QRect box(startX + s.x() * cell + 5,
                      startY + s.y() * cell + 5,
                      cell - 10, cell - 10);

            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#C8D2DC"));
            p.drawRoundedRect(box, 5, 5);

            p.setPen(QColor("#7C8B9A"));
            p.setFont(QFont("Arial", 7, QFont::Bold));
            p.drawText(box, Qt::AlignCenter, "RACK");
        }

        QPainterPath path;
        for (int i = 0; i < route.size(); i++)
        {
            QPointF center(
                startX + route[i].x() * cell + cell / 2.0,
                startY + route[i].y() * cell + cell / 2.0
            );

            if (i == 0)
                path.moveTo(center);
            else
                path.lineTo(center);
        }

        p.setPen(QPen(QColor("#A7E5D0"), 5,
                      Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);

        if (robotStep > 0)
        {
            QPainterPath completed;
            for (int i = 0; i <= robotStep; i++)
            {
                QPointF center(
                    startX + route[i].x() * cell + cell / 2.0,
                    startY + route[i].y() * cell + cell / 2.0
                );

                if (i == 0)
                    completed.moveTo(center);
                else
                    completed.lineTo(center);
            }

            p.setPen(QPen(QColor("#13A879"), 5,
                          Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(completed);
        }

        QPoint robot = route[robotStep];

        QPointF robotCenter(
            startX + robot.x() * cell + cell / 2.0,
            startY + robot.y() * cell + cell / 2.0
        );

        p.setPen(QPen(QColor("#D6F5E9"), 4));
        p.setBrush(QColor("#13A879"));
        p.drawEllipse(robotCenter, cell * 0.29, cell * 0.29);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(WHITE));
        p.drawEllipse(robotCenter, cell * 0.11, cell * 0.11);

        p.setPen(QColor("#667789"));
        p.setFont(QFont("Arial", 8));
        p.drawText(10, height() - 9,
                   "WAREHOUSE GRID  /  12 COLUMNS  x  8 ROWS");
    }
};

class MainWindow : public QMainWindow
{
    WarehouseMap *map;
    QTimer *timer;

    QLabel *position;
    QLabel *status;
    QLabel *stepInfo;
    QLabel *activity;
    QLabel *systemStatus;

    QProgressBar *progress;

    QPushButton *startButton;
    QPushButton *pauseButton;
    QPushButton *resumeButton;
    QPushButton *resetButton;
    QPushButton *stopButton;

    int currentStep = 0;
    bool emergencyStopped = false;

    void logActivity(QString message)
    {
        activity->setText(
            QDateTime::currentDateTime().toString("hh:mm:ss")
            + "    " + message
        );
    }

    void updateDisplay()
    {
        QPoint point = map->route[currentStep];

        position->setText(
            "X: " + QString::number(point.x() + 1)
            + "     Y: " + QString::number(point.y() + 1)
        );

        int percent = currentStep * 100 / (map->route.size() - 1);
        progress->setValue(percent);

        stepInfo->setText(
            QString::number(currentStep) + " / "
            + QString::number(map->route.size() - 1)
            + " WAYPOINTS"
        );

        map->setStep(currentStep);
    }

    void setStatus(QString value, QString color)
    {
        status->setText(value);
        status->setStyleSheet(
            "color:" + color + "; background:transparent;"
            "font-weight:bold;"
        );
    }

    void startRobot()
    {
        if (emergencyStopped)
        {
            logActivity("Emergency stop active. Reset required.");
            return;
        }

        if (currentStep >= map->route.size() - 1)
        {
            logActivity("Route completed. Reset to run again.");
            return;
        }

        timer->start(650);
        map->running = true;
        setStatus("ROBOT RUNNING", GREEN);
        logActivity("Robot movement started.");
    }

    void pauseRobot()
    {
        if (timer->isActive())
        {
            timer->stop();
            map->running = false;
            setStatus("MOVEMENT PAUSED", "#D18B35");
            logActivity("Robot movement paused.");
        }
    }

    void resumeRobot()
    {
        if (emergencyStopped)
        {
            logActivity("Cannot resume during emergency stop.");
            return;
        }

        if (currentStep < map->route.size() - 1)
        {
            timer->start(650);
            map->running = true;
            setStatus("ROBOT RUNNING", GREEN);
            logActivity("Robot movement resumed.");
        }
    }

    void resetRobot()
    {
        timer->stop();
        currentStep = 0;
        emergencyStopped = false;
        map->running = false;

        updateDisplay();
        setStatus("READY FOR COMMAND", GREEN);
        logActivity("Route reset successfully.");
    }

    void emergencyStop()
    {
        timer->stop();
        emergencyStopped = true;
        map->running = false;

        setStatus("EMERGENCY STOP", RED);
        logActivity("EMERGENCY STOP ACTIVATED.");
    }

    QFrame *makeStat(QString heading, QString value,
                     QString subtitle, QString accent)
    {
        QFrame *card = makeCard();

        QVBoxLayout *layout = new QVBoxLayout(card);
        layout->setContentsMargins(16, 11, 16, 11);
        layout->setSpacing(3);

        QLabel *top = makeLabel(heading, 9, MUTED, true);
        QLabel *main = makeLabel(value, 21, DARK, true);
        QLabel *bottom = makeLabel(subtitle, 9, accent);

        layout->addWidget(top);
        layout->addWidget(main);
        layout->addWidget(bottom);

        return card;
    }

public:
    MainWindow()
    {
        setWindowTitle("B13 | Warehouse Operations Centre");
        resize(1600, 790);
        setMinimumSize(1250, 680);

        QWidget *central = new QWidget;
        central->setStyleSheet("background:" + LIGHT + ";");
        setCentralWidget(central);

        QVBoxLayout *root = new QVBoxLayout(central);
        root->setContentsMargins(22, 17, 22, 15);
        root->setSpacing(13);

        QHBoxLayout *header = new QHBoxLayout;

        QVBoxLayout *brand = new QVBoxLayout;
        brand->setSpacing(3);

        QLabel *title = makeLabel(
            "WAREHOUSE OPERATIONS", 22, NAVY, true);

        QLabel *subtitle = makeLabel(
            "AUTONOMOUS ROBOT CONTROL AND NAVIGATION",
            9, MUTED, true);

        brand->addWidget(title);
        brand->addWidget(subtitle);

        header->addLayout(brand);
        header->addStretch();

        QFrame *liveBox = makeCard();
        QHBoxLayout *liveLayout = new QHBoxLayout(liveBox);
        liveLayout->setContentsMargins(15, 10, 15, 10);

        QLabel *dot = makeLabel("●", 13, GREEN, true);
        systemStatus = makeLabel("SYSTEM ONLINE", 10, DARK, true);

        liveLayout->addWidget(dot);
        liveLayout->addWidget(systemStatus);

        header->addWidget(liveBox);
        root->addLayout(header);

        QHBoxLayout *stats = new QHBoxLayout;
        stats->setSpacing(12);

        stats->addWidget(makeStat(
            "ROBOT ID", "R-01", "Autonomous unit", GREEN));

        stats->addWidget(makeStat(
            "OPERATION MODE", "MANUAL", "Control interface", "#5576A0"));

        stats->addWidget(makeStat(
            "ROUTE STATUS", "READY", "Navigation prepared", "#D18B35"));

        stats->addWidget(makeStat(
            "BATTERY LEVEL", "100%", "Power monitoring", GREEN));

        root->addLayout(stats);

        QHBoxLayout *mainArea = new QHBoxLayout;
        mainArea->setSpacing(14);

        QFrame *mapCard = makeCard();
        QVBoxLayout *mapLayout = new QVBoxLayout(mapCard);
        mapLayout->setContentsMargins(17, 15, 17, 14);
        mapLayout->setSpacing(9);

        QHBoxLayout *mapHeader = new QHBoxLayout;

        QVBoxLayout *mapHeading = new QVBoxLayout;
        mapHeading->setSpacing(3);

        mapHeading->addWidget(makeLabel(
            "Warehouse Navigation Map", 15, DARK, true));

        mapHeading->addWidget(makeLabel(
            "Live robot position and planned route",
            9, MUTED));

        mapHeader->addLayout(mapHeading);
        mapHeader->addStretch();

        QLabel *zone = makeLabel(
            "ZONE A   /   LEVEL 01", 9, GREEN, true);

        mapHeader->addWidget(zone);
        mapLayout->addLayout(mapHeader);

        map = new WarehouseMap;
        mapLayout->addWidget(map, 1);

        QHBoxLayout *legend = new QHBoxLayout;
        legend->setSpacing(18);

        legend->addWidget(makeLabel(
            "●  Robot position", 9, GREEN, true));

        legend->addWidget(makeLabel(
            "━  Planned route", 9, "#78BDA5", true));

        legend->addWidget(makeLabel(
            "■  Storage racks", 9, "#8795A4", true));

        legend->addStretch();

        mapLayout->addLayout(legend);
        mainArea->addWidget(mapCard, 4);

        QFrame *commandCard = makeCard();
        commandCard->setFixedWidth(315);

        QVBoxLayout *commandLayout = new QVBoxLayout(commandCard);
        commandLayout->setContentsMargins(17, 16, 17, 16);
        commandLayout->setSpacing(10);

        commandLayout->addWidget(makeLabel(
            "COMMAND STATION", 12, NAVY, true));

        QFrame *identity = makeCard("#F4F8F7");
        QVBoxLayout *identityLayout = new QVBoxLayout(identity);
        identityLayout->setContentsMargins(12, 10, 12, 10);
        identityLayout->setSpacing(3);

        identityLayout->addWidget(makeLabel(
            "AUTONOMOUS MOBILE UNIT", 8, MUTED, true));

        identityLayout->addWidget(makeLabel(
            "ROBOT R-01", 19, GREEN, true));

        identityLayout->addWidget(makeLabel(
            "Warehouse navigation system", 9, MUTED));

        commandLayout->addWidget(identity);

        commandLayout->addWidget(makeLabel(
            "LIVE ROBOT POSITION", 9, MUTED, true));

        position = makeLabel("X: 2     Y: 2", 19, DARK, true);
        commandLayout->addWidget(position);

        commandLayout->addWidget(makeLabel(
            "ROUTE COMPLETION", 9, MUTED, true));

        progress = new QProgressBar;
        progress->setRange(0, 100);
        progress->setValue(0);
        progress->setTextVisible(false);
        progress->setFixedHeight(10);

        progress->setStyleSheet(
            "QProgressBar {"
            "background:#E6EDF0;"
            "border:none;"
            "border-radius:5px;"
            "}"
            "QProgressBar::chunk {"
            "background:#13A879;"
            "border-radius:5px;"
            "}"
        );

        commandLayout->addWidget(progress);

        stepInfo = makeLabel("0 / 18 WAYPOINTS", 9, MUTED, true);
        commandLayout->addWidget(stepInfo);

        QFrame *separator = new QFrame;
        separator->setFixedHeight(1);
        separator->setStyleSheet("background:#E7EBEF;");
        commandLayout->addWidget(separator);

        commandLayout->addWidget(makeLabel(
            "MOVEMENT CONTROLS", 9, MUTED, true));

        startButton = makeButton("▶   START ROBOT", GREEN);
        pauseButton = makeButton("Ⅱ   PAUSE ROBOT", "#52677F");
        resumeButton = makeButton("▶   RESUME ROBOT", "#247F9C");
        resetButton = makeButton("↻   RESET ROUTE", "#E9EEF2", NAVY);
        stopButton = makeButton("■   EMERGENCY STOP", RED);

        commandLayout->addWidget(startButton);
        commandLayout->addWidget(pauseButton);
        commandLayout->addWidget(resumeButton);
        commandLayout->addWidget(resetButton);
        commandLayout->addWidget(stopButton);

        commandLayout->addStretch();

        QFrame *statusBox = makeCard("#F4F8F7");
        QVBoxLayout *statusLayout = new QVBoxLayout(statusBox);
        statusLayout->setContentsMargins(12, 9, 12, 9);
        statusLayout->setSpacing(4);

        statusLayout->addWidget(makeLabel(
            "CURRENT UNIT STATUS", 8, MUTED, true));

        status = makeLabel("READY FOR COMMAND", 10, GREEN, true);
        statusLayout->addWidget(status);

        commandLayout->addWidget(statusBox);

        mainArea->addWidget(commandCard, 0);
        root->addLayout(mainArea, 1);

        QFrame *activityCard = makeCard();
        QHBoxLayout *activityLayout = new QHBoxLayout(activityCard);
        activityLayout->setContentsMargins(15, 10, 15, 10);
        activityLayout->setSpacing(12);

        activityLayout->addWidget(makeLabel(
            "ACTIVITY LOG", 9, GREEN, true));

        QFrame *line = new QFrame;
        line->setFixedSize(1, 27);
        line->setStyleSheet("background:#E0E7EB;");
        activityLayout->addWidget(line);

        activity = makeLabel(
            "System initialized. Awaiting robot command.",
            9, "#657587");

        activityLayout->addWidget(activity, 1);

        activityLayout->addWidget(makeLabel(
            "B13  /  MEMOONA MODULE", 8, MUTED, true));

        root->addWidget(activityCard);

        timer = new QTimer(this);

        connect(timer, &QTimer::timeout, this, [this]()
        {
            if (currentStep < map->route.size() - 1)
            {
                currentStep++;
                updateDisplay();

                if (currentStep == map->route.size() - 1)
                {
                    timer->stop();
                    map->running = false;
                    setStatus("ROUTE COMPLETED", GREEN);
                    logActivity("Destination reached. Route completed.");
                }
                else
                {
                    logActivity("Robot moved to next waypoint.");
                }
            }
        });

        connect(startButton, &QPushButton::clicked,
                this, [this]() { startRobot(); });

        connect(pauseButton, &QPushButton::clicked,
                this, [this]() { pauseRobot(); });

        connect(resumeButton, &QPushButton::clicked,
                this, [this]() { resumeRobot(); });

        connect(resetButton, &QPushButton::clicked,
                this, [this]() { resetRobot(); });

        connect(stopButton, &QPushButton::clicked,
                this, [this]() { emergencyStop(); });

        updateDisplay();
    }
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setStyle("Fusion");

    MainWindow window;
    window.show();

    return app.exec();
}

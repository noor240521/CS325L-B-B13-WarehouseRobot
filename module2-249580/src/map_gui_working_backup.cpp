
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

    QVector<QPoint> route = {
        {1,1},{2,1},{3,1},{3,2},{3,3},
        {4,3},{5,3},{6,3},{6,4},{6,5},
        {7,5},{8,5},{9,5},{9,4},{9,3},
        {10,3},{10,2},{10,1},{11,1}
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

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        p.fillRect(rect(),QColor("#101C2C"));

        const int cols = 12;
        const int rows = 8;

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
            {1,2},{1,3},{1,4},
            {4,1},{4,2},{4,5},{4,6},
            {7,1},{7,2},{7,3},
            {8,6},{8,7},
            {10,5},{10,6}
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

        // Robot
        QPoint robot = route[robotStep];

        QPointF robotCenter(
            startX+robot.x()*cellW+cellW/2.0,
            startY+robot.y()*cellH+cellH/2.0);

        p.setPen(QPen(QColor("#B5F7DF"),4));
        p.setBrush(QColor("#16C995"));
        p.drawEllipse(robotCenter,cellH*0.27,cellH*0.27);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#FFFFFF"));
        p.drawEllipse(robotCenter,cellH*0.10,cellH*0.10);

        // Map footer
        p.setPen(QColor("#91A3B8"));
        p.setFont(QFont("DejaVu Sans",8));
        p.drawText(12,height()-12,
                   "WAREHOUSE GRID  |  12 COLUMNS x 8 ROWS");
    }
};

class MainWindow : public QMainWindow
{
    WarehouseMap *map;
    QTimer *timer;

    QLabel *position;
    QLabel *status;
    QLabel *stepInfo;
    QLabel *routeStat;
    QLabel *activity;

    QProgressBar *progress;

    int currentStep = 0;
    bool emergencyStopped = false;

    QPushButton *startButton;
    QPushButton *pauseButton;
    QPushButton *resumeButton;
    QPushButton *resetButton;
    QPushButton *stopButton;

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

        int percent = currentStep*100/(map->route.size()-1);

        progress->setValue(percent);

        stepInfo->setText(
            QString::number(currentStep) + " / "
            + QString::number(map->route.size()-1)
            + " WAYPOINTS");

        map->setStep(currentStep);

        if(currentStep==map->route.size()-1)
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
        if(emergencyStopped)
        {
            logActivity("Emergency stop active. Reset required.");
            return;
        }

        if(currentStep>=map->route.size()-1)
        {
            logActivity("Route completed. Reset to run again.");
            return;
        }

        timer->start(650);
        setStatus("ROBOT RUNNING",GREEN);
        logActivity("Robot movement started.");
    }

    void pauseRobot()
    {
        if(timer->isActive())
        {
            timer->stop();
            setStatus("MOVEMENT PAUSED","#E9B65C");
            logActivity("Robot movement paused.");
        }
    }

    void resumeRobot()
    {
        if(emergencyStopped)
        {
            logActivity("Cannot resume during emergency stop.");
            return;
        }

        if(currentStep<map->route.size()-1)
        {
            timer->start(650);
            setStatus("ROBOT RUNNING",GREEN);
            logActivity("Robot movement resumed.");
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
        timer->stop();
        emergencyStopped=true;

        setStatus("EMERGENCY STOP",RED);
        logActivity("EMERGENCY STOP ACTIVATED.");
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

    MainWindow()
    {
        setWindowTitle("B13 | Warehouse Operations Centre");
        resize(1600,790);
        setMinimumSize(1250,680);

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
        QVBoxLayout *identityLayout=new QVBoxLayout(identity);
        identityLayout->setContentsMargins(10,7,10,7);
        identityLayout->setSpacing(2);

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

        // MOVEMENT TIMER
        timer=new QTimer(this);

        connect(timer,&QTimer::timeout,this,[this]()
        {
            if(currentStep<map->route.size()-1)
            {
                currentStep++;
                updateDisplay();

                if(currentStep==map->route.size()-1)
                {
                    timer->stop();
                    setStatus("ROUTE COMPLETED",GREEN);
                    logActivity(
                        "Destination reached. Route completed.");
                }
                else
                {
                    logActivity(
                        "Robot moved to next waypoint.");
                }
            }
        });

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

        updateDisplay();
    }
};

int main(int argc,char *argv[])
{
    QApplication app(argc,argv);
    app.setStyle("Fusion");

    MainWindow window;
    window.show();

    return app.exec();
}

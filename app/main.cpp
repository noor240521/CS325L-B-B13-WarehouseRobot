#include <QApplication>
#include <QMainWindow>
#include <QTabWidget>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QProgressBar>
#include <QTableWidget>
#include <QHeaderView>
#include <QProcess>
#include <QRegularExpression>
#include <QList>
#include <QColor>
#include <QBrush>
#include <QFont>
#include <signal.h>

const int ORDERS = 6;

// Colour used for each order state
static QColor stateColor(const QString &s) {
    if (s == "Working")   return QColor("#38bdf8");
    if (s == "Done")      return QColor("#4ade80");
    if (s == "Restarted") return QColor("#fbbf24");
    if (s == "Stopped")   return QColor("#f87171");
    return QColor("#94a3b8");   // Waiting
}

// A small summary card: big number + title
static QFrame *makeCard(const QString &title, QLabel *value, const QString &color) {
    QFrame *card = new QFrame();
    card->setObjectName("card");
    QVBoxLayout *l = new QVBoxLayout(card);
    l->setContentsMargins(14, 10, 14, 10);
    l->setSpacing(2);
    value->setStyleSheet("font-size: 28px; font-weight: bold; color: " + color + ";");
    QLabel *t = new QLabel(title);
    t->setStyleSheet("color: #94a3b8; font-size: 11px; letter-spacing: 1px;");
    l->addWidget(value);
    l->addWidget(t);
    return card;
}

static const char *STYLE = R"(
QMainWindow, QWidget#page { background-color: #0f172a; }
QWidget { color: #e2e8f0; font-family: 'Segoe UI', 'Ubuntu', sans-serif; font-size: 13px; }
QTabWidget::pane { border: none; }
QTabBar::tab { background: #1e293b; color: #94a3b8; padding: 9px 26px; border-top-left-radius: 8px; border-top-right-radius: 8px; margin-right: 3px; }
QTabBar::tab:selected { background: #334155; color: white; font-weight: bold; }
QFrame#card, QFrame#panel { background-color: #1e293b; border: 1px solid #334155; border-radius: 12px; }
QPushButton { background-color: #334155; color: #e2e8f0; border: none; border-radius: 8px; padding: 9px 16px; font-weight: bold; }
QPushButton:hover { background-color: #475569; }
QPushButton:disabled { background-color: #1e293b; color: #475569; }
QPushButton#start { background-color: #16a34a; color: white; }
QPushButton#start:hover { background-color: #22c55e; }
QPushButton#start:disabled { background-color: #1e293b; color: #475569; }
QPushButton#shutdown { background-color: #475569; }
QPushButton#shutdown:disabled { background-color: #1e293b; color: #475569; }
QPushButton#estop { background-color: #dc2626; color: white; font-size: 15px; padding: 12px 16px; }
QPushButton#estop:hover { background-color: #ef4444; }
QPushButton#estop:disabled { background-color: #1e293b; color: #475569; }
QPushButton#resume { background-color: #0284c7; color: white; padding: 12px 16px; }
QPushButton#resume:hover { background-color: #0ea5e9; }
QPushButton#resume:disabled { background-color: #1e293b; color: #475569; }
QTableWidget { background-color: #1e293b; alternate-background-color: #243247; border: 1px solid #334155; border-radius: 12px; gridline-color: transparent; selection-background-color: #334155; }
QHeaderView::section { background-color: #0f172a; color: #94a3b8; padding: 8px; border: none; font-weight: bold; }
QProgressBar { background-color: #0f172a; border: 1px solid #334155; border-radius: 9px; text-align: center; color: white; font-size: 11px; }
QProgressBar::chunk { background-color: #0ea5e9; border-radius: 8px; }
QTableWidget QWidget { background-color: transparent; }
)";

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyleSheet(STYLE);

    QMainWindow window;
    window.setWindowTitle("B13 Warehouse Robot Coordinator");
    QTabWidget *tabs = new QTabWidget();
    window.setCentralWidget(tabs);

    // ---------- Fleet tab (Member 1: Fleet Controller) ----------
    QWidget *fleetTab = new QWidget();
    fleetTab->setObjectName("page");
    QVBoxLayout *layout = new QVBoxLayout(fleetTab);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    // Header
    QLabel *title = new QLabel("Fleet Controller");
    title->setStyleSheet("font-size: 24px; font-weight: bold; color: white;");
    QLabel *subtitle = new QLabel("B13 Warehouse Robot Coordinator  |  Orders, robots and zones");
    subtitle->setStyleSheet("color: #94a3b8;");
    QLabel *status = new QLabel("Ready");
    status->setAlignment(Qt::AlignCenter);
    status->setMinimumWidth(150);
    status->setStyleSheet("background-color: #334155; color: #e2e8f0; border-radius: 13px; padding: 6px 16px; font-weight: bold;");

    QVBoxLayout *titleBox = new QVBoxLayout();
    titleBox->setSpacing(0);
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);
    QHBoxLayout *header = new QHBoxLayout();
    header->addLayout(titleBox);
    header->addStretch();
    header->addWidget(status);
    layout->addLayout(header);

    // Summary cards
    QLabel *cntWaiting = new QLabel("0");
    QLabel *cntWorking = new QLabel("0");
    QLabel *cntDone = new QLabel("0");
    QLabel *cntIssue = new QLabel("0");
    QHBoxLayout *cardRow = new QHBoxLayout();
    cardRow->setSpacing(12);
    cardRow->addWidget(makeCard("WAITING", cntWaiting, "#94a3b8"));
    cardRow->addWidget(makeCard("WORKING", cntWorking, "#38bdf8"));
    cardRow->addWidget(makeCard("DONE", cntDone, "#4ade80"));
    cardRow->addWidget(makeCard("RESTARTED / STOPPED", cntIssue, "#fbbf24"));
    layout->addLayout(cardRow);

    // Buttons
    QPushButton *startButton = new QPushButton("Start orders");
    startButton->setObjectName("start");
    QPushButton *stopButton = new QPushButton("Shut down (like Ctrl+C)");
    stopButton->setObjectName("shutdown");
    stopButton->setEnabled(false);

    QPushButton *estopButton = new QPushButton("E-STOP (all zones)");
    estopButton->setObjectName("estop");
    QPushButton *resumeButton = new QPushButton("Resume all");
    resumeButton->setObjectName("resume");
    QPushButton *stopA = new QPushButton("Stop zone A");
    QPushButton *resumeA = new QPushButton("Resume zone A");
    QPushButton *stopB = new QPushButton("Stop zone B");
    QPushButton *resumeB = new QPushButton("Resume zone B");

    QList<QPushButton*> controlButtons;
    controlButtons << estopButton << resumeButton << stopA << resumeA << stopB << resumeB;
    for (int i = 0; i < controlButtons.size(); i++) {
        controlButtons[i]->setEnabled(false);      // only usable while the controller runs
        controlButtons[i]->setCursor(Qt::PointingHandCursor);
    }
    startButton->setCursor(Qt::PointingHandCursor);
    stopButton->setCursor(Qt::PointingHandCursor);

    QHBoxLayout *row1 = new QHBoxLayout();
    row1->addWidget(startButton);
    row1->addWidget(stopButton);

    QHBoxLayout *row2 = new QHBoxLayout();
    row2->addWidget(estopButton, 2);
    row2->addWidget(resumeButton, 1);

    // Zone panels
    QLabel *zoneA = new QLabel("Zone A: running");
    QLabel *zoneB = new QLabel("Zone B: running");
    zoneA->setAlignment(Qt::AlignCenter);
    zoneB->setAlignment(Qt::AlignCenter);

    auto styleZone = [](QLabel *z, bool stopped) {
        QString bg = stopped ? "#7f1d1d" : "#14532d";
        QString fg = stopped ? "#fca5a5" : "#86efac";
        z->setStyleSheet("background-color: " + bg + "; color: " + fg +
                         "; border-radius: 10px; padding: 10px; font-weight: bold; font-size: 14px;");
    };
    styleZone(zoneA, false);
    styleZone(zoneB, false);

    QVBoxLayout *colA = new QVBoxLayout();
    colA->addWidget(zoneA);
    QHBoxLayout *btnA = new QHBoxLayout();
    btnA->addWidget(stopA);
    btnA->addWidget(resumeA);
    colA->addLayout(btnA);

    QVBoxLayout *colB = new QVBoxLayout();
    colB->addWidget(zoneB);
    QHBoxLayout *btnB = new QHBoxLayout();
    btnB->addWidget(stopB);
    btnB->addWidget(resumeB);
    colB->addLayout(btnB);

    QHBoxLayout *zoneRow = new QHBoxLayout();
    zoneRow->setSpacing(14);
    zoneRow->addLayout(colA);
    zoneRow->addLayout(colB);

    // Orders table
    QTableWidget *table = new QTableWidget(ORDERS, 4);
    QStringList headers;
    headers << "Order" << "Zone" << "State" << "Progress";
    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(40);

    layout->addLayout(row1);
    layout->addLayout(row2);
    layout->addLayout(zoneRow);
    layout->addWidget(table, 1);
    tabs->addTab(fleetTab, "Fleet");

    // Recount the summary cards from the table
    auto updateCounts = [=]() {
        int w = 0, k = 0, d = 0, x = 0;
        for (int i = 0; i < ORDERS; i++) {
            QString s = table->item(i, 2)->text();
            if (s == "Waiting") w++;
            else if (s == "Working") k++;
            else if (s == "Done") d++;
            else x++;
        }
        cntWaiting->setText(QString::number(w));
        cntWorking->setText(QString::number(k));
        cntDone->setText(QString::number(d));
        cntIssue->setText(QString::number(x));
    };

    // Set the state text of one order (with colour)
    auto setState = [=](int order, const QString &text) {
        if (order < 1 || order > ORDERS) return;
        QTableWidgetItem *it = table->item(order - 1, 2);
        it->setText(text);
        it->setForeground(QBrush(stateColor(text)));
        QFont f = it->font();
        f.setBold(true);
        it->setFont(f);
        updateCounts();
    };

    // Set the progress bar of one order
    auto setProgress = [=](int order, int step) {
        if (order < 1 || order > ORDERS) return;
        QWidget *cell = table->cellWidget(order - 1, 3);
        QProgressBar *bar = cell ? cell->findChild<QProgressBar*>() : nullptr;
        if (bar) {
            bar->setFormat("%v / 5");
            bar->setValue(step);
        }
    };

    // Status pill at the top
    auto setStatus = [=](const QString &text, const QString &bg) {
        status->setText(text);
        status->setStyleSheet("background-color: " + bg +
            "; color: white; border-radius: 13px; padding: 6px 16px; font-weight: bold;");
    };

    // Fill the table with "Waiting" (odd orders = zone A, even orders = zone B)
    auto resetTable = [=]() {
        for (int i = 0; i < ORDERS; i++) {
            QString zone = ((i + 1) % 2 == 1) ? "A" : "B";
            QTableWidgetItem *c0 = new QTableWidgetItem("#" + QString::number(i + 1));
            QTableWidgetItem *c1 = new QTableWidgetItem("Zone " + zone);
            QTableWidgetItem *c2 = new QTableWidgetItem("Waiting");
            c0->setTextAlignment(Qt::AlignCenter);
            c1->setTextAlignment(Qt::AlignCenter);
            c2->setForeground(QBrush(stateColor("Waiting")));
            table->setItem(i, 0, c0);
            table->setItem(i, 1, c1);
            table->setItem(i, 2, c2);

            QWidget *wrap = new QWidget();
            QHBoxLayout *wl = new QHBoxLayout(wrap);
            wl->setContentsMargins(10, 0, 14, 0);
            QProgressBar *bar = new QProgressBar();
            bar->setRange(0, 5);
            bar->setValue(0);
            bar->setFormat("-");
            bar->setFixedHeight(18);
            wl->addWidget(bar);
            table->setCellWidget(i, 3, wrap);
        }
        updateCounts();
    };
    resetTable();

    // ---------- The Fleet Controller runs as a separate process ----------
    QProcess *controller = new QProcess(&window);
    controller->setWorkingDirectory("../module1-249589");
    controller->setProcessChannelMode(QProcess::MergedChannels);

    QString *pending = new QString();   // text that does not end in a full line yet

    // Called by Qt whenever the controller prints something (the window never waits)
    QObject::connect(controller, &QProcess::readyReadStandardOutput, [=]() {
        *pending += QString::fromUtf8(controller->readAllStandardOutput());
        int cut = pending->lastIndexOf('\n');
        if (cut < 0) return;
        QString complete = pending->left(cut);
        *pending = pending->mid(cut + 1);

        QStringList lines = complete.split('\n');
        for (int k = 0; k < lines.size(); k++) {
            QString line = lines[k];
            QRegularExpressionMatch m;

            m = QRegularExpression("order (\\d+) given to a robot").match(line);
            if (m.hasMatch()) {
                setState(m.captured(1).toInt(), "Working");
            }

            m = QRegularExpression("Robot (\\d+) step (\\d+)").match(line);
            if (m.hasMatch()) {
                setProgress(m.captured(1).toInt(), m.captured(2).toInt());
            }

            m = QRegularExpression("Reaped robot for order (\\d+)").match(line);
            if (m.hasMatch()) {
                setState(m.captured(1).toInt(), "Done");
                setProgress(m.captured(1).toInt(), 5);
            }

            m = QRegularExpression("Robot for order (\\d+) was killed").match(line);
            if (m.hasMatch()) {
                setState(m.captured(1).toInt(), "Restarted");
            }

            // Extra feature: STATE|ORDER|3|STOPPED
            m = QRegularExpression("STATE\\|ORDER\\|(\\d+)\\|(\\w+)").match(line);
            if (m.hasMatch()) {
                if (m.captured(2) == "STOPPED") setState(m.captured(1).toInt(), "Stopped");
                else setState(m.captured(1).toInt(), "Working");
            }

            // Extra feature: STATE|ZONE|A|STOPPED
            m = QRegularExpression("STATE\\|ZONE\\|(\\w)\\|(\\w+)").match(line);
            if (m.hasMatch()) {
                bool stopped = (m.captured(2) == "STOPPED");
                QString text = "Zone " + m.captured(1) + ": ";
                text += stopped ? "STOPPED" : "running";
                QLabel *z = (m.captured(1) == "A") ? zoneA : zoneB;
                z->setText(text);
                styleZone(z, stopped);
            }
        }
    });

    // When the controller ends
    QObject::connect(controller,
        QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
        [=](int code, QProcess::ExitStatus) {
            if (code == 0) setStatus("Finished", "#16a34a");
            else setStatus("Stopped", "#b91c1c");
            startButton->setEnabled(true);
            stopButton->setEnabled(false);
            for (int i = 0; i < controlButtons.size(); i++) {
                controlButtons[i]->setEnabled(false);
            }
        });

    // If ./fleet_controller cannot start
    QObject::connect(controller, &QProcess::errorOccurred, [=](QProcess::ProcessError) {
        if (controller->state() == QProcess::NotRunning) {
            setStatus("Could not start ./fleet_controller (build it first)", "#b91c1c");
            startButton->setEnabled(true);
            stopButton->setEnabled(false);
        }
    });

    // Send one command line to the controller (it reads commands from stdin)
    auto sendCommand = [controller](const char *cmd) {
        if (controller->state() == QProcess::Running) {
            controller->write(cmd);
        }
    };

    // Start button
    QObject::connect(startButton, &QPushButton::clicked, [=]() {
        resetTable();
        zoneA->setText("Zone A: running");
        zoneB->setText("Zone B: running");
        styleZone(zoneA, false);
        styleZone(zoneB, false);
        setStatus("Running...", "#0284c7");
        startButton->setEnabled(false);
        stopButton->setEnabled(true);
        for (int i = 0; i < controlButtons.size(); i++) {
            controlButtons[i]->setEnabled(true);
        }
        controller->start("./fleet_controller", QStringList());
    });

    // Shut down button: sends SIGINT, the same as pressing Ctrl+C
    QObject::connect(stopButton, &QPushButton::clicked, [=]() {
        if (controller->state() != QProcess::NotRunning) {
            ::kill((pid_t)controller->processId(), SIGINT);
            setStatus("Stopping...", "#d97706");
        }
    });

    // E-Stop and Zone Stop buttons
    QObject::connect(estopButton, &QPushButton::clicked, [=]() { sendCommand("ESTOP\n"); });
    QObject::connect(resumeButton, &QPushButton::clicked, [=]() { sendCommand("RESUME\n"); });
    QObject::connect(stopA, &QPushButton::clicked, [=]() { sendCommand("ZSTOP A\n"); });
    QObject::connect(resumeA, &QPushButton::clicked, [=]() { sendCommand("ZRESUME A\n"); });
    QObject::connect(stopB, &QPushButton::clicked, [=]() { sendCommand("ZSTOP B\n"); });
    QObject::connect(resumeB, &QPushButton::clicked, [=]() { sendCommand("ZRESUME B\n"); });

    // When the window is closed: stop the controller cleanly first
    QObject::connect(&app, &QApplication::aboutToQuit, [=]() {
        if (controller->state() != QProcess::NotRunning) {
            ::kill((pid_t)controller->processId(), SIGINT);
            controller->waitForFinished(3000);
        }
    });

    window.resize(760, 700);
    window.show();
    return app.exec();
}

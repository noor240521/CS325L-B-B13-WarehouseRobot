#include <QApplication>
#include <QMainWindow>
#include <QTabWidget>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QProcess>
#include <QRegularExpression>
#include <QList>
#include <signal.h>

const int ORDERS = 6;

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QMainWindow window;
    window.setWindowTitle("B13 Warehouse Robot Coordinator");
    QTabWidget *tabs = new QTabWidget();
    window.setCentralWidget(tabs);

    // ---------- Fleet tab (Member 1: Fleet Controller) ----------
    QWidget *fleetTab = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(fleetTab);

    QLabel *status = new QLabel("Ready");
    QLabel *zoneA = new QLabel("Zone A: running");
    QLabel *zoneB = new QLabel("Zone B: running");

    QPushButton *startButton = new QPushButton("Start orders");
    QPushButton *stopButton = new QPushButton("Shut down (like Ctrl+C)");
    stopButton->setEnabled(false);

    // Extra feature buttons: E-Stop and Zone Stop
    QPushButton *estopButton = new QPushButton("E-STOP (all zones)");
    estopButton->setStyleSheet("background-color: #c0392b; color: white; font-weight: bold;");
    QPushButton *resumeButton = new QPushButton("Resume all");
    QPushButton *stopA = new QPushButton("Stop zone A");
    QPushButton *resumeA = new QPushButton("Resume zone A");
    QPushButton *stopB = new QPushButton("Stop zone B");
    QPushButton *resumeB = new QPushButton("Resume zone B");

    QList<QPushButton*> controlButtons;
    controlButtons << estopButton << resumeButton << stopA << resumeA << stopB << resumeB;
    for (int i = 0; i < controlButtons.size(); i++) {
        controlButtons[i]->setEnabled(false);      // only usable while the controller runs
    }

    QHBoxLayout *row1 = new QHBoxLayout();
    row1->addWidget(startButton);
    row1->addWidget(stopButton);

    QHBoxLayout *row2 = new QHBoxLayout();
    row2->addWidget(estopButton);
    row2->addWidget(resumeButton);

    QHBoxLayout *row3 = new QHBoxLayout();
    row3->addWidget(stopA);
    row3->addWidget(resumeA);
    row3->addWidget(stopB);
    row3->addWidget(resumeB);

    QHBoxLayout *zoneRow = new QHBoxLayout();
    zoneRow->addWidget(zoneA);
    zoneRow->addWidget(zoneB);

    QTableWidget *table = new QTableWidget(ORDERS, 4);
    QStringList headers;
    headers << "Order" << "Zone" << "State" << "Progress";
    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);

    layout->addWidget(status);
    layout->addLayout(row1);
    layout->addLayout(row2);
    layout->addLayout(row3);
    layout->addLayout(zoneRow);
    layout->addWidget(table);
    tabs->addTab(fleetTab, "Fleet");

    // Fill the table with "Waiting" (odd orders = zone A, even orders = zone B)
    auto resetTable = [table]() {
        for (int i = 0; i < ORDERS; i++) {
            QString zone = ((i + 1) % 2 == 1) ? "A" : "B";
            table->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
            table->setItem(i, 1, new QTableWidgetItem(zone));
            table->setItem(i, 2, new QTableWidgetItem("Waiting"));
            table->setItem(i, 3, new QTableWidgetItem("-"));
        }
    };
    resetTable();

    // Change one cell of the table
    auto setCell = [table](int order, int col, const QString &text) {
        if (order >= 1 && order <= ORDERS) {
            table->item(order - 1, col)->setText(text);
        }
    };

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
                setCell(m.captured(1).toInt(), 2, "Working");
            }

            m = QRegularExpression("Robot (\\d+) step (\\d+)").match(line);
            if (m.hasMatch()) {
                setCell(m.captured(1).toInt(), 3, m.captured(2) + " / 5");
            }

            m = QRegularExpression("Reaped robot for order (\\d+)").match(line);
            if (m.hasMatch()) {
                setCell(m.captured(1).toInt(), 2, "Done");
            }

            m = QRegularExpression("Robot for order (\\d+) was killed").match(line);
            if (m.hasMatch()) {
                setCell(m.captured(1).toInt(), 2, "Restarted");
            }

            // Extra feature: STATE|ORDER|3|STOPPED
            m = QRegularExpression("STATE\\|ORDER\\|(\\d+)\\|(\\w+)").match(line);
            if (m.hasMatch()) {
                if (m.captured(2) == "STOPPED") setCell(m.captured(1).toInt(), 2, "Stopped");
                else setCell(m.captured(1).toInt(), 2, "Working");
            }

            // Extra feature: STATE|ZONE|A|STOPPED
            m = QRegularExpression("STATE\\|ZONE\\|(\\w)\\|(\\w+)").match(line);
            if (m.hasMatch()) {
                QString text = "Zone " + m.captured(1) + ": ";
                if (m.captured(2) == "STOPPED") text += "STOPPED";
                else text += "running";
                if (m.captured(1) == "A") zoneA->setText(text);
                else zoneB->setText(text);
            }
        }
    });

    // When the controller ends
    QObject::connect(controller,
        QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
        [=](int code, QProcess::ExitStatus) {
            if (code == 0) status->setText("Finished");
            else status->setText("Stopped");
            startButton->setEnabled(true);
            stopButton->setEnabled(false);
            for (int i = 0; i < controlButtons.size(); i++) {
                controlButtons[i]->setEnabled(false);
            }
        });

    // If ./fleet_controller cannot start
    QObject::connect(controller, &QProcess::errorOccurred, [=](QProcess::ProcessError) {
        if (controller->state() == QProcess::NotRunning) {
            status->setText("Could not start ./fleet_controller (build it first)");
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
        status->setText("Running...");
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
            status->setText("Stopping...");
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

    window.resize(620, 460);
    window.show();
    return app.exec();
}

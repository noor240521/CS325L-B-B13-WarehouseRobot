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
    QPushButton *startButton = new QPushButton("Start orders");
    QPushButton *stopButton = new QPushButton("Stop (like Ctrl+C)");
    stopButton->setEnabled(false);

    QHBoxLayout *buttons = new QHBoxLayout();
    buttons->addWidget(startButton);
    buttons->addWidget(stopButton);

    QTableWidget *table = new QTableWidget(ORDERS, 3);
    QStringList headers;
    headers << "Order" << "State" << "Progress";
    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);

    layout->addWidget(status);
    layout->addLayout(buttons);
    layout->addWidget(table);
    tabs->addTab(fleetTab, "Fleet");

    // Fill the table with "Waiting"
    auto resetTable = [table]() {
        for (int i = 0; i < ORDERS; i++) {
            table->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
            table->setItem(i, 1, new QTableWidgetItem("Waiting"));
            table->setItem(i, 2, new QTableWidgetItem("-"));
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
    controller->setWorkingDirectory("../fleet_controller");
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
                setCell(m.captured(1).toInt(), 1, "Working");
            }

            m = QRegularExpression("Robot (\\d+) step (\\d+)").match(line);
            if (m.hasMatch()) {
                setCell(m.captured(1).toInt(), 2, m.captured(2) + " / 5");
            }

            m = QRegularExpression("Reaped robot for order (\\d+)").match(line);
            if (m.hasMatch()) {
                setCell(m.captured(1).toInt(), 1, "Done");
            }

            m = QRegularExpression("Robot for order (\\d+) was killed").match(line);
            if (m.hasMatch()) {
                setCell(m.captured(1).toInt(), 1, "Restarted");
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
        });

    // If ./fleet_controller cannot start
    QObject::connect(controller, &QProcess::errorOccurred, [=](QProcess::ProcessError) {
        if (controller->state() == QProcess::NotRunning) {
            status->setText("Could not start ./fleet_controller (build it first)");
            startButton->setEnabled(true);
            stopButton->setEnabled(false);
        }
    });

    // Start button
    QObject::connect(startButton, &QPushButton::clicked, [=]() {
        resetTable();
        status->setText("Running...");
        startButton->setEnabled(false);
        stopButton->setEnabled(true);
        controller->start("./fleet_controller");
    });

    // Stop button: sends SIGINT, the same as pressing Ctrl+C
    QObject::connect(stopButton, &QPushButton::clicked, [=]() {
        if (controller->state() != QProcess::NotRunning) {
            ::kill((pid_t)controller->processId(), SIGINT);
            status->setText("Stopping...");
        }
    });

    // When the window is closed: stop the controller cleanly first
    QObject::connect(&app, &QApplication::aboutToQuit, [=]() {
        if (controller->state() != QProcess::NotRunning) {
            ::kill((pid_t)controller->processId(), SIGINT);
            controller->waitForFinished(3000);
        }
    });

    window.resize(500, 350);
    window.show();
    return app.exec();
}

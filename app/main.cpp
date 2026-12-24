#include "main_window.h"
#include "theme.h"

#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("B13 Warehouse Robot Coordinator");
    app.setOrganizationName("B13 Robotics");
    app.setStyleSheet(Theme::globalStyleSheet());

    MainWindow window;
    window.show();
    return app.exec();
}

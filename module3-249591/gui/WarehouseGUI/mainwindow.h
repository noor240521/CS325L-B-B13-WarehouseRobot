#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class InventoryWindow : public QMainWindow
{
    Q_OBJECT

public:
    InventoryWindow(QWidget *parent = nullptr);
    ~InventoryWindow();

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H

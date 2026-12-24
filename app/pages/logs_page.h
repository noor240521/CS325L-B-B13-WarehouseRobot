#ifndef B13_LOGS_PAGE_H
#define B13_LOGS_PAGE_H

#include <QWidget>

class QComboBox;
class QLineEdit;
class QTableWidget;
class LogService;

class LogsPage : public QWidget {
    Q_OBJECT
public:
    explicit LogsPage(LogService *logger, QWidget *parent = nullptr);

private:
    void rebuildTable();

    LogService *m_logger;
    QComboBox *m_moduleFilter;
    QComboBox *m_levelFilter;
    QLineEdit *m_searchEdit;
    QTableWidget *m_table;
};

#endif // B13_LOGS_PAGE_H

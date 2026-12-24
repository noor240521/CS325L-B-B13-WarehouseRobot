QT += widgets
CONFIG += c++17

TARGET = b13_gui

INCLUDEPATH += . \
    services \
    widgets \
    pages \
    ../module3-249591/include

SOURCES += \
    main.cpp \
    main_window.cpp \
    services/log_service.cpp \
    services/fleet_service.cpp \
    services/traffic_service.cpp \
    services/inventory_service.cpp \
    widgets/warehouse_map_widget.cpp \
    pages/dashboard_page.cpp \
    pages/fleet_page.cpp \
    pages/traffic_page.cpp \
    pages/inventory_page.cpp \
    pages/charging_page.cpp \
    pages/logs_page.cpp \
    pages/system_info_page.cpp \
    ../module3-249591/src/inventory.cpp

HEADERS += \
    theme.h \
    main_window.h \
    services/log_service.h \
    services/fleet_service.h \
    services/traffic_service.h \
    services/inventory_service.h \
    widgets/ui_helpers.h \
    widgets/warehouse_map_widget.h \
    pages/dashboard_page.h \
    pages/fleet_page.h \
    pages/traffic_page.h \
    pages/inventory_page.h \
    pages/charging_page.h \
    pages/logs_page.h \
    pages/system_info_page.h \
    ../module3-249591/include/inventory.h

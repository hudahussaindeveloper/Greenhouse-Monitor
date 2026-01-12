QT       += core gui charts

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

SOURCES += \
    battery.cpp \
    greenhousecontroller.cpp \
    main.cpp \
    mainwindow.cpp \
    monitoringsession.cpp \
    sensormanager.cpp \
    sensorsimulator.cpp \
    zonesensor.cpp

HEADERS += \
    battery.h \
    greenhousecontroller.h \
    mainwindow.h \
    monitoringsession.h \
    sensormanager.h \
    sensorsimulator.h \
    zonesensor.h

FORMS += \
    mainwindow.ui

qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

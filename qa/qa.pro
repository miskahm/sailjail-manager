TEMPLATE = app
TARGET = sjm-qa
CONFIG += c++14 link_pkgconfig
QT += quick concurrent dbus network
PKGCONFIG += sailfishapp
INCLUDEPATH += ../src
SOURCES += main.cpp ../src/manager.cpp ../src/activity.cpp ../src/observations.cpp
HEADERS += ../src/manager.h ../src/activity.h

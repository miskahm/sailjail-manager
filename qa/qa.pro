TEMPLATE = app
TARGET = sjm-qa
CONFIG += c++14 link_pkgconfig
QT += quick concurrent dbus
PKGCONFIG += sailfishapp
INCLUDEPATH += ../src
SOURCES += main.cpp ../src/manager.cpp
HEADERS += ../src/manager.h

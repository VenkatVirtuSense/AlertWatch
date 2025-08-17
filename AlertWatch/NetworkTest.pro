QT -= gui
QT += network

CONFIG += console
CONFIG -= app_bundle

DEFINES += QT_DEPRECATED_WARNINGS

QMAKE_CXXFLAGS += --std=c++17 -Wno-psabi
QMAKE_LFLAGS += -Wl,--build-id

SOURCES += \
	src/network-test/main.cpp \
	src/network-test/network-test.cpp \
	src/CurlEasy.cpp \
	src/CurlMulti.cpp

# Qt's MOC requires this

HEADERS += \
	include/network-test/network-test.h \
	include/CurlEasy.h \
	include/CurlMulti.h

INCLUDEPATH += \
	include

LIBS += -lcurl

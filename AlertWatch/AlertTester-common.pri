QT -= gui
QT += xml

CONFIG += console debug
CONFIG -= app_bundle

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

QMAKE_CXXFLAGS += --std=c++1z -Wno-psabi
QMAKE_LFLAGS += -Wl,--build-id


INCLUDEPATH += -I include

LIBS += -lcurl -lsodium

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

SOURCES += \
	src/tester/alert-runner.cpp \
	src/tester/converge.cpp \
	src/tester/curl-log-reading.cpp \
	src/tester/endless.cpp \
	src/tester/evaluate-logs.cpp \
	src/tester/file-name-and-hash.cpp \
	src/tester/fps-log-reading.cpp \
	src/tester/freeze.cpp \
	src/tester/hash-repo.cpp \
	src/tester/main.cpp \
	src/tester/modify-test-case.cpp \
	src/tester/qstring-conversions.cpp \
	src/tester/read-file.cpp \
	src/tester/show-test-case.cpp \
	src/tester/test-case-json.cpp \
	src/tester/tester.cpp \
	src/tester/time-format.cpp \
	src/tester/xml-merge.cpp

HEADERS += \
	include/base64.h \
	include/cxxopts.hpp \
	include/json.hpp \
	include/json_fwd.hpp \
    include/tester/alert-runner.h \
    include/tester/config.h \
    include/tester/curl-log-reading.h \
    include/tester/endless.h \
    include/tester/evaluate-logs.h \
    include/tester/fps-log-reading.h \
    include/tester/freeze.h \
    include/tester/hash-repo.h \
    include/tester/qstring-conversions.h \
    include/tester/read-file.h \
    include/tester/test-case-json.h \
    include/tester/tester.h

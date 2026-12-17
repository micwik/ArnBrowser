# Common part of the ArnBrowser test programs: the ArnBrowser sources and ArnLib.

ARN += client qml discover
include(ArnLib.pri)

CONFIG += c++17 console
CONFIG -= app_bundle
QT     += testlib

TEMPLATE = app

QMAKE_CXXFLAGS_WARN_ON = -Wall
QMAKE_CXXFLAGS_WARN_ON += -Wno-deprecated-declarations  # As in ArnBrowser.pro

# Another source folder can be given, e.g. to run the tests on an older version of ArnBrowser
isEmpty(ARNBROWSER_SRC): ARNBROWSER_SRC = $$PWD/../../src
exists($$ARNBROWSER_SRC/ArnBrowser.pri) {
    include($$ARNBROWSER_SRC/ArnBrowser.pri)
} else {
    error("$$ARNBROWSER_SRC/ArnBrowser.pri not found")
}

HEADERS += $$PWD/UtestCommon.hpp $$PWD/UtMain.hpp
SOURCES += $$PWD/UtestVer.cpp

# The helper server, built by tests.pro next to this program
UT_SERVER = $$OUT_PWD/../ArnBrowserTestServer/ArnBrowserTestServer
win32: UT_SERVER = $${UT_SERVER}.exe
DEFINES += UT_SERVERPATH=\\\"$$UT_SERVER\\\"

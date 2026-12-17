# Helper program for the ArnBrowser tests: a small Arn server with known data on loopback.
# Started by the tests, a program of its own as client and server can't share one Arn data tree.

ARN += server
include(../common/ArnLib.pri)

QT += gui  # For the picture

TARGET = ArnBrowserTestServer
CONFIG += c++17 console
CONFIG -= app_bundle

TEMPLATE = app

QMAKE_CXXFLAGS_WARN_ON = -Wall
QMAKE_CXXFLAGS_WARN_ON += -Wno-deprecated-declarations  # As in ArnBrowser.pro

SOURCES += ArnBrowserTestServer.cpp

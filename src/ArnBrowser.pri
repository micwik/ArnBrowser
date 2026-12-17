# The ArnBrowser sources except main.cpp, used by ../ArnBrowser.pro and by the tests in ../tests
# ARN tells if QML is used.

QT += gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

INCLUDEPATH += $$PWD

SOURCES += \
    $$PWD/MainWindow.cpp \
    $$PWD/TermWindow.cpp \
    $$PWD/MultiDelegate.cpp \
    $$PWD/Math.cpp \
    $$PWD/ScreenUtil.cpp \
    $$PWD/CodeWindow.cpp \
    $$PWD/ArnModel.cpp \
    $$PWD/ManageWindow.cpp \
    $$PWD/VcsWindow.cpp \
    $$PWD/DiscoverWindow.cpp \
    $$PWD/MTextEdit.cpp \
    $$PWD/Connector.cpp \
    $$PWD/LogWindow.cpp \
    $$PWD/LoginDialog.cpp \
    $$PWD/SettingsWindow.cpp \
    $$PWD/ChatServWindow.cpp \
    $$PWD/SettingsHandler.cpp

HEADERS += \
    $$PWD/MainWindow.hpp \
    $$PWD/TermWindow.hpp \
    $$PWD/MultiDelegate.hpp \
    $$PWD/ItemDataRole.hpp \
    $$PWD/Math.hpp \
    $$PWD/ScreenUtil.hpp \
    $$PWD/CodeWindow.hpp \
    $$PWD/ArnModel.hpp \
    $$PWD/MTextEdit.hpp \
    $$PWD/ManageWindow.hpp \
    $$PWD/VcsWindow.hpp \
    $$PWD/DiscoverWindow.hpp \
    $$PWD/Connector.hpp \
    $$PWD/LogWindow.hpp \
    $$PWD/LoginDialog.hpp \
    $$PWD/SettingsWindow.hpp \
    $$PWD/ChatServWindow.hpp \
    $$PWD/SettingsHandler.hpp

FORMS += \
    $$PWD/MainWindow.ui \
    $$PWD/TermWindow.ui \
    $$PWD/CodeWindow.ui \
    $$PWD/ManageWindow.ui \
    $$PWD/VcsWindow.ui \
    $$PWD/DiscoverWindow.ui \
    $$PWD/LogWindow.ui \
    $$PWD/LoginDialog.ui \
    $$PWD/SettingsWindow.ui \
    $$PWD/ChatServWindow.ui

RESOURCES += $$PWD/files.qrc

contains(ARN, qml) {
    DEFINES += QMLRUN
    SOURCES += $$PWD/QmlRunWindow.cpp
    HEADERS += $$PWD/QmlRunWindow.hpp
}

# ARN += core       # Level 1: Basic Arn functionality without any tcp and syncing
ARN += client     # Level 2: Client TCP functionality with sync etc
# ARN += server     # Level 3: Server TCP functionality with persistence etc
# ARN += scriptjs   # Java script support QT >= 5 (new QJSEngine)
# ARN += script     # Java script support QT <= 5 (legacy QtScriptEngine)
# ARN += scriptauto # Java script support depend on Qt version & ArnLib: scriptjs (prefered) or script
ARN += qml        # QML support
# ARN += zeroconf   # Using part of Bonjour (R), Apple's (R) implementation of zero-configuration networking.
ARN += discover   # High level service discovery using <zeroconf> and optionally <server> for remote config.
#
CONFIG += ArnLibCompile  # Compile ArnLib source into application. Be ware, breaks LGPL.
# CONFIG += ArnRealFloat   # Use float as real type, default is double. Must be same in application & lib pro-file.
# CONFIG += mDnsIntern     # Use internal mDNS code for zero-config (no external dependency)
#
win32 {
    CONFIG += mDnsIntern
    CONFIG += ArnLibCompile
}
greaterThan(QT_MAJOR_VERSION, 4) {
    QMFEATURES=$$[QMAKEFEATURES]
    isEmpty(QMFEATURES) {
        win32: QMAKEFEATURES *= $$PWD/../qtfeatures   # '*=' because of 3 passes under Windows
        # win32: QMAKEFEATURES *= $$PWD/../ArnLib   # '*=' because of 3 passes under Windows
        else:  QMAKEFEATURES *= /usr/include/qtfeatures
        cache(QMAKEFEATURES, set transient super)
    }
    # load(arnlib)      # Alt. 1) Load arnlib.prf here
    CONFIG += arnlib  # Alt. 2) Load arnlib.prf after parsing project file
} else {
    include($$PWD/../ArnLib/arnlib.prf)
}

# Usage of js aware code editor
# CONFIG += qscintilla

# CONFIG += c++11
QMAKE_CXXFLAGS += -std=c++11
QMAKE_CXXFLAGS_WARN_ON = -Wall -Wno-deprecated-declarations

TARGET = ArnBrowser
TEMPLATE = app
OBJECTS_DIR = build
MOC_DIR = build
RCC_DIR = build
UI_DIR = build

# All sources except main.cpp, also used by the tests
include(src/ArnBrowser.pri)

SOURCES += src/main.cpp

RC_FILE = src/arnbrowser_ico.rc

OTHER_FILES += \
    README.md \
    doc/Install.md \
    doc/Todo.md \
    doc/int/test_coverage.md



qscintilla {
    DEFINES += QSCINTILLA

    win32:CONFIG(release, debug|release): LIBS += -L$$OUT_PWD/../QScintilla/Qt4/release/ -lqscintilla2
    else:win32:CONFIG(debug, debug|release): LIBS += -L$$OUT_PWD/../QScintilla/Qt4/debug/ -lqscintilla2
    else:unix: LIBS += -L$$OUT_PWD/../QScintilla/Qt4/ -lqscintilla2

    INCLUDEPATH += $$PWD/../QScintilla/Qt4
}

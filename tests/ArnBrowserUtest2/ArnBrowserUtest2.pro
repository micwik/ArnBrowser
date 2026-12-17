# ArnBrowser unit tests 2: the main window connected over loopback to ArnBrowserTestServer.
# All tests run in this one process.

TARGET = ArnBrowserUtest2

!equals(PWD, $$OUT_PWD):exists($$PWD/UtConnect.moc) {
    warning("Stale in-source build files in $$PWD break this build, run 'make distclean' there or delete them")
}

include(../common/ArnBrowserTest.pri)

SOURCES += ArnBrowserUtest2.cpp \
    UtConnect.cpp \
    UtTree.cpp

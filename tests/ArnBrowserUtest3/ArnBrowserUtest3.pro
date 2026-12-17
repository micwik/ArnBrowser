# ArnBrowser unit tests 3: the Discover window. Needs a running mDNS daemon, skipped without it.
# All tests run in this one process.

TARGET = ArnBrowserUtest3

!equals(PWD, $$OUT_PWD):exists($$PWD/UtDiscover.moc) {
    warning("Stale in-source build files in $$PWD break this build, run 'make distclean' there or delete them")
}

include(../common/ArnBrowserTest.pri)

SOURCES += ArnBrowserUtest3.cpp \
    UtDiscover.cpp

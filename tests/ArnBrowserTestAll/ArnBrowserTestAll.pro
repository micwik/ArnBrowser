# ArnBrowser tests, all in one program: the tests of ArnBrowserUtest1, ArnBrowserUtest2 and
# ArnBrowserUtest3 (when configured in ../ArnBrowserUtestConf.pri), run in this one process.

include(../ArnBrowserUtestConf.pri)

TARGET = ArnBrowserTestAll

UT1 = $$PWD/../ArnBrowserUtest1
UT2 = $$PWD/../ArnBrowserUtest2
UT3 = $$PWD/../ArnBrowserUtest3

!equals(PWD, $$OUT_PWD):exists($$PWD/../ArnBrowserUtest*/*.moc) {
    warning("Stale in-source build files in $$PWD/.. break this build, run 'make distclean' there or delete them")
}

include(../common/ArnBrowserTest.pri)

DEFINES += ARNUTEST_ALL

SOURCES += ArnBrowserTestAll.cpp \
    $$UT1/ArnBrowserUtest1.cpp \
    $$UT1/UtHelper.cpp \
    $$UT1/UtModel.cpp \
    $$UT1/UtDelegate.cpp \
    $$UT1/UtWindow.cpp \
    $$UT1/UtPersistWin.cpp \
    $$UT2/ArnBrowserUtest2.cpp \
    $$UT2/UtConnect.cpp \
    $$UT2/UtTree.cpp

ArnBrowserUtest3 {
    DEFINES += ARNBROWSERUTEST3
    SOURCES += \
        $$UT3/ArnBrowserUtest3.cpp \
        $$UT3/UtDiscover.cpp
}

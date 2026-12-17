# ArnBrowser unit tests 1: no network. Helper classes, the tree model, the cell editors and each
# window on its own, with local Arn data and made up replies.
# All tests run in this one process.

TARGET = ArnBrowserUtest1

!equals(PWD, $$OUT_PWD):exists($$PWD/UtHelper.moc) {
    warning("Stale in-source build files in $$PWD break this build, run 'make distclean' there or delete them")
}

include(../common/ArnBrowserTest.pri)

SOURCES += ArnBrowserUtest1.cpp \
    UtHelper.cpp \
    UtModel.cpp \
    UtDelegate.cpp \
    UtWindow.cpp \
    UtPersistWin.cpp

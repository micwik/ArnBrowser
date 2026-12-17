# ArnLib for the test programs, set ARN before including this. As in ArnBrowser.pro the ArnLib
# source is compiled in, from the ArnLib folder beside the ArnBrowser folder.

ARNLIB_SRC = $$clean_path($$PWD/../../../ArnLib)
!exists($$ARNLIB_SRC/src/ArnLib.pri): error("ArnLib source not found, put it in $$ARNLIB_SRC")

CONFIG += ArnLibCompile
win32: CONFIG += mDnsIntern
!mDnsIntern: LIBS += -ldns_sd
include($$ARNLIB_SRC/src/ArnLib.pri)

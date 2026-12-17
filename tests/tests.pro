# ArnBrowser tests, build in a separate (shadow) build directory:
#   qmake6 <path>/tests/tests.pro && make
#   ArnBrowserUtest1/ArnBrowserUtest1 && ArnBrowserUtest2/ArnBrowserUtest2
#   ArnBrowserUtest3/ArnBrowserUtest3
#   ArnBrowserTestAll/ArnBrowserTestAll   (all the tests in one program)
# Needs Qt 5.12 or later and the ArnLib source beside ArnBrowser, as for ArnBrowser.pro.
# The tests run without a screen, set QT_QPA_PLATFORM (e.g. to "xcb") to see the windows.
# Line coverage is measured with coverage.py, see doc/int/test_coverage.md.
#
# Where to put a test:
# ArnBrowserUtest1: no network. Helper classes, the tree model, the cell editors and each window
#                   on its own, with local Arn data and made up replies.
# ArnBrowserUtest2: the main window connected over loopback to ArnBrowserTestServer, a program
#                   of its own as the client and the server can't share one Arn data tree.
# ArnBrowserUtest3: tests needing a running mDNS daemon (the Discover window), skipped without it.
#                   Switched in ArnBrowserUtestConf.pri.
# ArnBrowserTestAll: all of the above in one program, add a new test file there too.
include(ArnBrowserUtestConf.pri)

TEMPLATE = subdirs
SUBDIRS  = ArnBrowserTestServer ArnBrowserUtest1 ArnBrowserUtest2
ArnBrowserUtest3: SUBDIRS += ArnBrowserUtest3
SUBDIRS += ArnBrowserTestAll
ArnBrowserUtest2.depends  = ArnBrowserTestServer
ArnBrowserUtest3.depends  = ArnBrowserTestServer
ArnBrowserTestAll.depends = ArnBrowserTestServer

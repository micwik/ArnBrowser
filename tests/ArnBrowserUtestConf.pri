# Common settings for the ArnBrowser tests, included by tests.pro and ArnBrowserTestAll.pro.

# ArnBrowserUtest3 has the tests that need a running mDNS daemon, e.g. avahi. They are skipped
# when there is no daemon. Comment this out to not build them at all.
CONFIG += ArnBrowserUtest3

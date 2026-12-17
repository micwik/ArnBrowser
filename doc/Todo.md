ArnBrowser Todo
===============

Major
-----

* Markdown editor.


Minor
-----

* Support for QStringList type (edit, view and as "set").



Done in 4.2.1
-------------

* Needs ArnLib 4.2.1
* Fixed selection of ref in VCS window, had no effect in Qt6
* Filter in main window no longer gets stuck when the server denies access to a folder
* Filter in main window also shows the top folder when something inside it matches
* Closing the picture viewer no longer removes the picture from Arn
* Settings are saved also in Qt6, when leaving the Settings window with the Close button or Esc
* Closing the login dialog with its window button works as Cancel, login was stuck until restart
* Set Bits and Edit stay in the context menu after Set Bits has been used
* Free folders have content after a cancelled login, also after a reconnect (needs ArnLib 4.2.1 server)
* Login OK button is disabled while the user name is empty, login was stuck
* Esc closes the windows as the window button does, they were only hidden and a log was still written
* Added unit tests with coverage measurement, see tests/tests.pro and doc/int/test_coverage.md


Done in 4.2
-----------

* Needs ArnLib 4.2
* Fixed Log (file) from Pv path, added direction indicator to line
* Added Security version min setting
* Added login key rounds min setting


Done in 4.1
-----------

* Added support for SSL encryption (ArnLib 4.1)
* Added setting for encrypt policy


Done in 4.0
-----------

* Qt6 & ArnLib 4.0 adaptions
* Changed to use SyncMode::ExplicitMaster, then ArnServer is allways Master.
* Added support for SubEnum
* Changed to use c++11
* Added ArnLib config import with QMAKEFEATURES etc
* Added loadBinFile & saveBinFile
* Added font select in settings


Done in 3.1.5
-----------

* Added filter function.
* Added ctrl+g and ctrl+shift+g as key bindings for searching forward and backwards
* Term window: Added row counter. Settings: Added max rows option.
* Changed terminal font to monospace


Done in 3.1
-----------

* Context menu.
* Consistent display of "set" and "bitSet" values.
* Terminal history (redo) & search text window.
* Code edit search by key (Ctrl-F ...)
* Added double-click start terminal / editor


Done in 3.0
-----------

* Close and ReConnect to any Arn Server.
* Release button to restart view and release all synced ArnObjects.
  Can also be used at folder to release sub tree.
* New symbol to diff only known properties (leaves).
* Settings with generator for hash to login system.
* Settings with personal information to be used at server for identification (session).
* Chat dialog to server.
* Login dialog.
* Create and delete folders.

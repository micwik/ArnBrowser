# ArnBrowser – Test coverage

| | |
|---|---|
| Commit | `067123e`, branch `arn4`, plus the bug fixes up to this report |
| Report date | 2026-12-18 |
| Build | Qt 6.6.3, gcc 13.3.1 (`--coverage -O0`), Linux x86_64, ArnLib 4.2.1 compiled in, QML on, QScintilla off |
| Tests | `ArnBrowserTestAll` (the 8 test classes of ArnBrowserUtest1/2/3): **160 passed, 0 failed, 0 skipped** |
| Result | **99.2 % line coverage, 100 % function coverage** of `src/` (2733 of 2756 lines, 299 of 299 functions) |

The same tests also pass with Qt 5.15.2. No check is marked as a known failure, see "Bugs found".

## How to measure

    tests/coverage.py <build folder> [--qmake <qmake>] [--unrun] [--markdown]

- **Build and run:** the script builds `tests/tests.pro` in the given folder with gcc `--coverage -O0` and runs `ArnBrowserTestAll` once.
- **Collection:** `gcov --json-format` is read for every object file. No other tool is needed.
- **Scope:** all of `src/`, also the inline code in the headers. The generated moc, ui and qrc code is left out.

**Not measured** (not compiled in this build, so not in the numbers at all):
- `src/main.cpp`, the tests have a `main()` of their own
- the QScintilla editor code in `CodeWindow` and `MTextEdit`
- code only for Windows

Coverage shows which code ran, not that its result was checked.

## Test programs

| Program | Test class | Tests |
|---|---|---|
| ArnBrowserUtest1 | `UtHelper` | Math, window position on screen, paths, settings, text search |
| | `UtModel` | The tree model: values, "set", "bitSet", "property", "name", "info", hidden and destroyed items |
| | `UtDelegate` | All cell editors and painting of pictures |
| | `UtWindow` | Terminal, log, code, settings, chat, login and QML windows |
| | `UtPersistWin` | Manage and VCS windows, the test plays the part of the persist service |
| ArnBrowserUtest2 | `UtConnect` | Main window: connect, login, encryption, reconnect, chat, kill |
| | `UtTree` | Main window: tree, filter, buttons, context menu, files, release |
| ArnBrowserUtest3 | `UtDiscover` | Discover window, also connecting from it. Skipped without an mDNS daemon |

ArnBrowserUtest2 and 3 use a real Arn server on loopback, `ArnBrowserTestServer`.

**Not tested:** a server with a real version control system (the VCS replies are made up), Windows, and how it looks on a real screen.

## Lines not run

| Where | What |
|---|---|
| `MainWindow::connection()`, `doEndLogin()`, `doStartLogin()` | Disconnect when there is no contact with the server, abort after a fatal login problem, and the "Connection attacked" message |
| `MainWindow::handleFiltering()`, `commandLsReply()` | Matched folder removed during the search, a late reply from an ended search, and a case that is never supposed to happen |
| `MainWindow::changeEvent()` | Change of language |
| `ArnModel::doFakePath()` | A free path that is an item and not a folder |
| `ScreenUtil::visiblePos()` | No screen at all |
| Other | `break` and `}` that can't be reached |

## Bugs found

Marked in the tests with `QEXPECT_FAIL`, a test says "unexpectedly passed" when its bug is fixed.

None open. Fixed: after a cancelled login the free folders were empty, ArnLib synced nothing
before a login (`UtConnect::testLoginCancel`, needs ArnLib 4.2.1 at both ends).

Also seen, not used by the application: `MultiDelegate::setEditorData()` always checks a `QCheckBox`, as it uses the constant `QVariant::Bool` and not the value.

## Regression tests

These fail on the code from before the two fixes that come before the tests on arn4 (from `a78f714` on arn5), tested with `qmake ARNBROWSER_SRC=<old src>`:
- `UtPersistWin::testVcsRefs` and `testVcsTags` (Qt6): selecting a ref had no effect
- `UtConnect::testLoginCancelFilter`: the filter got stuck when the server denied access

These fail without the fix of the bug:
- `testViewPicture` in `UtDelegate` and `UtTree`: the picture was lost when its viewer was closed
- `UtWindow::testSettingsCloseButton` (Qt6): settings were not saved by the Close button or Esc
- `UtWindow::testLoginDialogResult` (Qt6): the Login dialog was not deleted
- `UtConnect::testLoginCancelReconnect`: the free folders were not synced again after a reconnect
- `UtWindow::testLoginDialog`: OK could be used with an empty user name, then the login was stuck
- `UtConnect::testLoginClose`: login was stuck after closing the Login dialog with its window button
- `UtTree::testSetBits`: Set Bits could only be used once for an item
- `testEscKey` in `UtWindow`, `UtPersistWin` and `UtDiscover`, and `UtWindow::testEscKeyLog`: Esc only hid the window

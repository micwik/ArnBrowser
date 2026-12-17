# ArnBrowser – Test coverage

| | |
|---|---|
| Commit | `f4d7c6d`, branch `arn4`, plus the tests added together with this report |
| Report date | 2026-12-18 |
| Build | Qt 6.6.3, gcc 13.3.1 (`--coverage -O0`), Linux x86_64, ArnLib 4.2.1 compiled in, QML on, QScintilla off |
| Tests | `ArnBrowserTestAll` (the 8 test classes of ArnBrowserUtest1/2/3): **153 passed, 0 failed, 0 skipped** |
| Result | **99.1 % line coverage, 100 % function coverage** of `src/` (2730 of 2754 lines, 297 of 297 functions) |

The same tests also pass with Qt 5.15.2. "Passed" includes 5 tests with checks marked as known failures, see "Bugs found". Two of them are only marked in Qt6.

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
| `MultiDelegate::setModelData()` | The class name `IconViewer`, no such class exists |
| Other | `break` and `}` that can't be reached |

## Bugs found

After a cancelled login the free folders were empty, fixed in ArnLib 4.2.1 (`UtConnect::testLoginCancel`).

Marked in the tests with `QEXPECT_FAIL`, a test says "unexpectedly passed" when its bug is fixed.

| Bug | Test |
|---|---|
| Settings changed in the Settings window are not saved with its Close button or the Esc key in Qt6, only when the window itself is closed. Qt6 has no close event for a dialog already hidden by `QDialog::accept()` or `reject()`. For the same reason the Settings window and the Login dialog are never deleted. | `UtWindow::testSettingsCloseButton`, `testLoginDialogResult` |
| A picture value is lost in Arn when its viewer is closed. `MultiDelegate::setModelData()` tests for the old class name `IconViewer`, so an empty value is stored. | `UtDelegate::testViewPicture`, `UtTree::testViewPicture` |
| "Set Bits" can only be used once. It changes the item to a number, and then both "Set Bits" and "Edit" are missing in the context menu until the item is released. | `UtTree::testSetBits` |

Also seen, not used by the application: `MultiDelegate::setEditorData()` always checks a `QCheckBox`, as it uses the constant `QVariant::Bool` and not the value.

## Regression tests

These fail on the code from before the two fixes that come before the tests on arn4 (from `a78f714` on arn5), tested with `qmake ARNBROWSER_SRC=<old src>`:
- `UtPersistWin::testVcsRefs` and `testVcsTags` (Qt6): selecting a ref had no effect
- `UtConnect::testLoginCancelFilter`: the filter got stuck when the server denied access

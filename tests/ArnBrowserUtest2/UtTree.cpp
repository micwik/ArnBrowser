// Tests of the main window tree when connected: values, filter, hidden items, context menu and
// opening of the other windows

#include "../common/UtMain.hpp"
#include "CodeWindow.hpp"
#include "LogWindow.hpp"
#include "ManageWindow.hpp"
#include "MultiDelegate.hpp"
#include "QmlRunWindow.hpp"
#include "SettingsWindow.hpp"
#include "TermWindow.hpp"
#include "VcsWindow.hpp"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGuiApplication>
#include <QStackedWidget>
#include <QTextEdit>


class UtTree : public QObject
{
    Q_OBJECT
private slots:
    void  initTestCase();
    void  init();
    void  cleanup();
    void  testValues();
    void  testEditValue();
    void  testViewPicture();
    void  testTooltip();
    void  testFilter();
    void  testFilterTopFolder();
    void  testFilterHiddenFolder();
    void  testFilterAgain();
    void  testFilterNoMatch();
    void  testHidden();
    void  testSelect();
    void  testButtons_data();
    void  testButtons();
    void  testWindowButtons();
    void  testTerminalEcho();
    void  testRunQml();
    void  testDoubleClick();
    void  testContextMenu();
    void  testSetBits();
    void  testBinaryFile();
    void  testRelease();
    void  testReleaseAll();
    void  testSettingsWindow();

private:
    QVariant  value( const QString& path);

    UtServer*  _server = nullptr;
    UtMain*  _main = nullptr;
};


void  UtTree::initTestCase()
{
    if (!UtEnv::isSettingsIsolated())
        QSKIP("The settings of the user would be changed on this platform");
}


void  UtTree::init()
{
    UtMain::clearSettings();
    _server = new UtServer;
    QVERIFY( _server->start());
    _main = new UtMain;
    _main->win.resize( 900, 700);
    QVERIFY( _main->connectTo( _server->port()));
}


void  UtTree::cleanup()
{
    delete _main;
    delete _server;
    _main   = nullptr;
    _server = nullptr;
}


//// Shown value for a path
QVariant  UtTree::value( const QString& path)
{
    QModelIndex  index = _main->expandTo( path);
    return index.sibling( index.row(), 1).data();
}


void  UtTree::testValues()
{
    QTRY_COMPARE( value("/data/text").toString(), QString("some text"));
    QTRY_COMPARE( value("/data/count").toInt(), 5);
    QTRY_COMPARE( value("/test/alpha/").toString(), QString("x"));  // From its "value"
}


//// A value edited in the tree is sent to the server
void  UtTree::testEditValue()
{
    QTRY_COMPARE( value("/data/text").toString(), QString("some text"));
    QModelIndex  index = _main->expandTo("/data/text");
    index = index.sibling( index.row(), 1);
    _main->view->setCurrentIndex( index);
    _main->view->edit( index);
    QLineEdit*  editor = qobject_cast<QLineEdit*>( _main->view->indexWidget( index));
    QVERIFY( editor);
    editor->setText("edited");
    QTest::keyClick( editor, Qt::Key_Return);
    QTRY_COMPARE( ArnM::valueString("/@host/data/text"), QString("edited"));

    //// Read it back from the server, after release of the local items
    QVERIFY( _main->menuSelect("/data/", "Release item(s)"));
    QTRY_COMPARE( value("/data/text").toString(), QString("edited"));
}


//// Looking at a picture doesn't change it
void  UtTree::testViewPicture()
{
    QModelIndex  index = _main->expandTo("/data/picture");
    QVERIFY( index.isValid());
    index = index.sibling( index.row(), 1);
    QTRY_COMPARE( index.data( Qt::EditRole).userType(), int( QMetaType::QImage));
    _main->view->setCurrentIndex( index);
    _main->view->edit( index);
    QPointer<PixmapViewer>  viewer = qobject_cast<PixmapViewer*>( _main->view->indexWidget( index));
    QVERIFY( viewer);
    viewer->reject();
    QTRY_VERIFY( !viewer);
    QEXPECT_FAIL("", "Known bug: the picture is lost in Arn when the viewer is closed", Continue);
    QCOMPARE( index.data( Qt::EditRole).userType(), int( QMetaType::QImage));
}


void  UtTree::testTooltip()
{
    QModelIndex  index = _main->expandTo("/test/alpha/");
    QVERIFY( index.isValid());
    QTRY_COMPARE( index.data( Qt::ToolTipRole).toString(), QString("line1\nline2"));
}


//// The filter finds matches in the whole tree on the server, shows them and hides the rest
void  UtTree::testFilter()
{
    _main->filter("alp[a-h]+");
    QTRY_VERIFY( _main->index("/test/alpha/").isValid());
    QTRY_VERIFY( _main->index("/deep/one/alphabet/").isValid());
    QTRY_VERIFY( !_main->isShown("/other/"));
    QTRY_VERIFY( !_main->isShown("/test/beta/"));
    QVERIFY( _main->isRowShown("/deep/one/alphabet/"));
    QVERIFY( _main->isRowShown("/deep/one/"));
    QVERIFY( _main->isRowShown("/test/alpha/"));
    QVERIFY( !_main->isShown("/data/"));

    _main->filter("");
    QTRY_VERIFY( _main->isShown("/other/"));
    QVERIFY( _main->isShown("/test/beta/"));
    QVERIFY( !_main->view->isExpanded( _main->index("/test/")));
}


//// All folders above a match are shown, also the one at the top of the tree
void  UtTree::testFilterTopFolder()
{
    _main->filter("alpha");
    QTRY_VERIFY( _main->index("/deep/one/alphabet/").isValid());
    QTRY_VERIFY( !_main->isShown("/other/"));
    QTRY_VERIFY( _main->isShown("/test/alpha/"));
    QTRY_VERIFY( _main->isShown("/deep/one/alphabet/"));
    QVERIFY( !_main->isShown("/test/beta/"));
}


//// A hidden folder isn't shown by what is in it, neither with or without a filter
void  UtTree::testFilterHiddenFolder()
{
    _main->button("viewHidden")->click();
    QVERIFY( _main->expandTo("/.hidden/value").isValid());
    _main->button("viewHidden")->click();
    QVERIFY( !_main->isShown("/.hidden/"));
    _main->filter("value");
    QTRY_VERIFY( _main->index("/other/gamma/value").isValid());
    QVERIFY( !_main->isShown("/.hidden/"));
    _main->filter("");
    QTRY_VERIFY( _main->isShown("/data/"));
    QVERIFY( !_main->isShown("/.hidden/"));
}


void  UtTree::testFilterAgain()
{
    _main->filter("gam");
    QTRY_VERIFY( _main->index("/other/gamma/").isValid());
    QTRY_VERIFY( !_main->isShown("/data/"));
    _main->filter("bet");
    QTRY_VERIFY( _main->index("/test/beta/").isValid());
    QTRY_VERIFY( !_main->isShown("/other/"));
    QTRY_VERIFY( _main->index("/deep/one/alphabet/").isValid());  // alphaBET

    //// The filter is also used on what is expanded a while after the search
    QTest::qWait( 3500);
    _main->filter("bet");
    QTRY_VERIFY( !_main->isShown("/data/"));
}


void  UtTree::testFilterNoMatch()
{
    _main->filter("nothing like this");
    for (const char* path : {"/test/", "/deep/", "/other/", "/data/"})
        QTRY_VERIFY( !_main->isShown( path));
    _main->filter("");
    QTRY_VERIFY( _main->isShown("/test/"));
}


//// Items with a leading "." and the provider end of pipes are only shown when selected
void  UtTree::testHidden()
{
    QTRY_VERIFY( _main->index("/.hidden/").isValid());
    QVERIFY( !_main->isShown("/.hidden/"));
    QVERIFY( _main->expandTo("/pipe/echo").isValid());
    QVERIFY( _main->waitIndex("/pipe/echo!").isValid());
    QVERIFY( _main->isShown("/pipe/echo"));
    QVERIFY( !_main->isShown("/pipe/echo!"));  // Default

    _main->button("hideBidir")->click();
    QVERIFY( _main->isShown("/pipe/echo!"));
    QVERIFY( !_main->isShown("/.hidden/"));
    _main->button("hideBidir")->click();
    QVERIFY( !_main->isShown("/pipe/echo!"));
    _main->button("viewHidden")->click();
    QVERIFY( _main->isShown("/pipe/echo!"));
    QVERIFY( _main->isShown("/.hidden/"));
}


void  UtTree::testSelect()
{
    QLineEdit*  path = _main->edit("pathEdit");
    QVERIFY( path->text().isEmpty());
    _main->select("/data/text");
    QCOMPARE( path->text(), QString("/data/text"));
    _main->select("/data/count");
    QCOMPARE( path->text(), QString("/data/count"));
    _main->select("/data/count");  // Click again deselects
    QVERIFY( path->text().isEmpty());
    QVERIFY( !_main->view->selectionModel()->hasSelection());
}


void  UtTree::testButtons_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<bool>("isTerminal");
    QTest::addColumn<bool>("isEdit");
    QTest::addColumn<bool>("isRun");
    QTest::newRow("text")   << "/data/text" << false << true << false;
    QTest::newRow("bytes")  << "/data/blob" << false << true << false;
    QTest::newRow("date")   << "/data/date" << false << false << false;
    QTest::newRow("folder") << "/data/" << false << false << false;
    QTest::newRow("qml")    << "/data/Main.qml" << false << true << true;
    QTest::newRow("pipe")   << "/pipe/echo" << true << true << false;
}


//// The buttons depend on the type of the selected item
void  UtTree::testButtons()
{
    QFETCH( QString, path);
    QFETCH( bool, isTerminal);
    QFETCH( bool, isEdit);
    QFETCH( bool, isRun);
    QModelIndex  index = _main->expandTo( path);
    QVERIFY( index.isValid());
    QTest::qWait( 100);  // Value and mode from the server
    _main->select( path);
    QCOMPARE( _main->edit("pathEdit")->text(), path);
    QCOMPARE( _main->button("terminalButton")->isEnabled(), isTerminal);
    QCOMPARE( _main->button("logButton")->isEnabled(), isTerminal);
    QCOMPARE( _main->button("editButton")->isEnabled(), isEdit);
    QCOMPARE( _main->button("runButton")->isEnabled(), isRun);
    QVERIFY( _main->button("manageButton")->isEnabled());
}


void  UtTree::testWindowButtons()
{
    QVERIFY( _main->expandTo("/pipe/echo").isValid());
    QTest::qWait( 100);
    _main->select("/pipe/echo");
    _main->click("logButton");
    LogWindow*  log = utWindow<LogWindow>();
    QVERIFY( log);
    QCOMPARE( log->windowTitle(), QString("Log /pipe/echo @127.0.0.1"));

    _main->select("/data/text");
    QTRY_COMPARE( value("/data/text").toString(), QString("some text"));
    _main->click("editButton");
    CodeWindow*  code = utWindow<CodeWindow>();
    QVERIFY( code);
    QCOMPARE( qobject_cast<QTextEdit*>( utChild<QStackedWidget>( code, "textEdit")->widget(0))->toPlainText(), QString("some text"));
    _main->click("manageButton");
    ManageWindow*  manage = utWindow<ManageWindow>();
    QVERIFY( manage);
    QCOMPARE( manage->windowTitle(), QString("Manage /data/text"));
    _main->click("vcsButton");
    QVERIFY( utWindow<VcsWindow>());
}


//// A text to the pipe is answered by the server
void  UtTree::testTerminalEcho()
{
    QVERIFY( _main->expandTo("/pipe/echo").isValid());
    QTest::qWait( 100);
    _main->select("/pipe/echo");
    _main->click("terminalButton");
    TermWindow*  term = utWindow<TermWindow>();
    QVERIFY( term);
    QVERIFY( term->windowTitle().startsWith("Terminal /pipe/echo @ 127.0.0.1:"));
    QLineEdit*  line = utChild<QLineEdit>( term, "lineEditRq");
    line->setText("hello");
    QTest::keyClick( line, Qt::Key_Return);
    QTRY_VERIFY( utChild<QTextEdit>( term, "textEdit")->toPlainText().contains("echo hello"));
}


void  UtTree::testRunQml()
{
    QTRY_VERIFY( value("/data/Main.qml").toString().startsWith("import"));
    _main->select("/data/Main.qml");
    _main->click("runButton");
    QmlRunWindow*  run = nullptr;
    const QWindowList  windows = QGuiApplication::topLevelWindows();
    for (QWindow* window : windows) {
        if (QmlRunWindow* w = qobject_cast<QmlRunWindow*>( window))
            run = w;
    }
    QVERIFY( run);
    QCOMPARE( run->title(), QString("QmlRun /data/Main.qml"));
    QTRY_COMPARE( run->status(), QQuickView::Ready);
    run->close();
}


//// Double click opens the terminal or the editor
void  UtTree::testDoubleClick()
{
    auto  doubleClick = [this]( const QString& path) {
        QPoint  pos = _main->view->visualRect( _main->expandTo( path)).center();
        QTest::mouseClick( _main->view->viewport(), Qt::LeftButton, Qt::NoModifier, pos);
        QTest::mouseDClick( _main->view->viewport(), Qt::LeftButton, Qt::NoModifier, pos);
    };
    QVERIFY( _main->expandTo("/pipe/echo").isValid());
    QTRY_COMPARE( value("/data/text").toString(), QString("some text"));
    QTRY_COMPARE( value("/data/date").toDate(), QDate( 2026, 2, 3));
    doubleClick("/pipe/echo");
    QVERIFY( utWindow<TermWindow>());
    doubleClick("/data/text");
    QVERIFY( utWindow<CodeWindow>());
    utWindow<CodeWindow>()->close();
    doubleClick("/data/date");  // Has no editor
    QVERIFY( !utWindow<CodeWindow>( 100));
}


void  UtTree::testContextMenu()
{
    QVERIFY( _main->expandTo("/pipe/echo").isValid());
    QVERIFY( _main->expandTo("/data/text").isValid());
    QTest::qWait( 100);
    QCOMPARE( _main->menuTexts(""), QStringList("Release all"));
    QCOMPARE( _main->menuTexts("/data/"), QStringList({"Manage", "Release item(s)"}));
    QCOMPARE( _main->menuTexts("/data/text"),
              QStringList({"Edit", "Load binfile", "Save binfile", "Set Bits", "Manage", "Release item(s)"}));
    QVERIFY( _main->menuTexts("/data/Main.qml").contains("Run"));
    QStringList  pipeTexts = _main->menuTexts("/pipe/echo");
    QVERIFY( pipeTexts.contains("Terminal"));
    QVERIFY( pipeTexts.contains("Log"));

    QVERIFY( _main->menuSelect("/data/", "Manage"));
    QVERIFY( utWindow<ManageWindow>());
}


//// Change some of the bits of a value
void  UtTree::testSetBits()
{
    ArnItem  bits("/@host/data/bits");
    QVERIFY( _main->expandTo("/data/bits").isValid());
    QTRY_COMPARE( bits.toInt(), 1);
    auto  answer = []( const QString& mask, const QString& value, QDialogButtonBox::StandardButton button) {
        return [=]( QDialog* dialog) {
            const QList<QLineEdit*>  edits = dialog->findChildren<QLineEdit*>();
            edits.value(0)->setText( mask);
            edits.value(1)->setText( value);
            dialog->findChild<QDialogButtonBox*>()->button( button)->click();
        };
    };
    UtDialogs  dialogs;
    dialogs.answer<QDialog>( answer("7", "0", QDialogButtonBox::Cancel));
    QVERIFY( _main->menuSelect("/data/bits", "Set Bits"));
    QCOMPARE( bits.toInt(), 1);
    dialogs.answer<QDialog>( answer("6", "4", QDialogButtonBox::Ok));
    QVERIFY( _main->menuSelect("/data/bits", "Set Bits"));
    QCOMPARE( bits.toInt(), 5);
    QEXPECT_FAIL("", "Known bug: Set Bits is missing when it has been used, as the type is changed", Continue);
    QVERIFY( _main->menuTexts("/data/bits").contains("Set Bits"));
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
}


void  UtTree::testBinaryFile()
{
    const QByteArray  data("\x00\x01\xff bin", 7);
    const QString  loadName = UtEnv::filePath("load.bin");
    const QString  saveName = UtEnv::filePath("save.bin");
    {
        QFile  file( loadName);
        QVERIFY( file.open( QIODevice::WriteOnly));
        file.write( data);
    }
    QTRY_COMPARE( value("/data/blob").toString(), QString("blob"));
    auto  cancel = []( QFileDialog* dialog) { dialog->reject(); };

    UtDialogs  dialogs;
    dialogs.answer<QFileDialog>( cancel);
    QVERIFY( _main->menuSelect("/data/blob", "Load binfile"));
    QCOMPARE( ArnM::valueByteArray("/@host/data/blob"), QByteArray("blob"));
    dialogs.answer<QFileDialog>( utChooseFile( loadName));
    QVERIFY( _main->menuSelect("/data/blob", "Load binfile"));
    QCOMPARE( ArnM::valueByteArray("/@host/data/blob"), data);

    dialogs.answer<QFileDialog>( cancel);
    QVERIFY( _main->menuSelect("/data/blob", "Save binfile"));
    QVERIFY( !QFile::exists( saveName));
    dialogs.answer<QFileDialog>( utChooseFile( saveName));
    QVERIFY( _main->menuSelect("/data/blob", "Save binfile"));
    QFile  file( saveName);
    QVERIFY( file.open( QIODevice::ReadOnly));
    QCOMPARE( file.readAll(), data);
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
}


//// A released folder is closed, and can be expanded again with values from the server
void  UtTree::testRelease()
{
    QTRY_COMPARE( value("/data/text").toString(), QString("some text"));
    QVERIFY( ArnM::exist("/@host/data/text"));
    _main->select("/data/");
    QCOMPARE( _main->edit("pathEdit")->text(), QString("/data/"));
    _main->click("releaseButton");
    QTRY_VERIFY( !ArnM::exist("/@host/data/text"));
    QVERIFY( _main->edit("pathEdit")->text().isEmpty());
    QVERIFY( _main->waitIndex("/data/").isValid());
    QTRY_COMPARE( value("/data/text").toString(), QString("some text"));
}


void  UtTree::testReleaseAll()
{
    QTRY_COMPARE( value("/data/text").toString(), QString("some text"));
    QVERIFY( _main->menuSelect("", "Release all"));
    QVERIFY( !ArnM::exist("/@host/data/text"));
    QVERIFY( _main->waitTree());
    QTRY_COMPARE( value("/data/text").toString(), QString("some text"));
}


//// The settings are used next time there is a connection
void  UtTree::testSettingsWindow()
{
    _main->click("settingsButton");
    SettingsWindow*  settings = utWindow<SettingsWindow>();
    QVERIFY( settings);
    utChild<QLineEdit>( settings, "userNameEdit")->setText("New Name");
    settings->close();
    QTRY_COMPARE( QSettings("MicTron", "ArnBrowser").value("set/userName").toString(), QString("New Name"));
}


QObject*  newUtTree()  { return new UtTree; }

#include "UtTree.moc"

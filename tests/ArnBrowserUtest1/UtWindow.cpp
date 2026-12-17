// Tests of the windows on their own, with local Arn data: TermWindow, LogWindow, CodeWindow,
// SettingsWindow, ChatServWindow, LoginDialog and QmlRunWindow

#include "../common/UtestCommon.hpp"
#include "Connector.hpp"
#include "SettingsHandler.hpp"
#include "TermWindow.hpp"
#include "LogWindow.hpp"
#include "CodeWindow.hpp"
#include "SettingsWindow.hpp"
#include "ChatServWindow.hpp"
#include "LoginDialog.hpp"
#include "QmlRunWindow.hpp"
#include <ArnInc/ArnClient.hpp>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFontDialog>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QQuickItem>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTextEdit>


//// The text editor of a code window, the other page is the viewer
static QTextEdit*  utEditor( CodeWindow* win)
{
    return qobject_cast<QTextEdit*>( utChild<QStackedWidget>( win, "textEdit")->widget(0));
}


class UtWindow : public QObject
{
    Q_OBJECT
private slots:
    void  init();
    void  cleanup();
    void  testTermInput();
    void  testTermHistory();
    void  testTermFind();
    void  testTermMaxRows();
    void  testTermItemDestroyed();
    void  testLog();
    void  testLogBrowse();
    void  testCodeEdit();
    void  testCodeFindKeys();
    void  testCodeFindButtons();
    void  testCodeHtml();
    void  testCodeFiles();
    void  testCodeFileErrors();
    void  testSettingsValues();
    void  testSettingsCloseButton();
    void  testSettingsHash();
    void  testSettingsFont();
    void  testChat();
    void  testLoginDialog_data();
    void  testLoginDialog();
    void  testLoginDialogResult();
    void  testQmlRun();
    void  testWindowPosSaved();
    void  testEscKey();
    void  testEscKeyLog();

private:
    Connector*  _con = nullptr;
    UtSettings*  _set = nullptr;
};


//// Opens a pipe pair like a terminal does, the messages of each end are collected
class UtPipe
{
public:
    UtPipe( const QString& path)
    {
        _rq.addMode( Arn::ObjectMode::Pipe);
        _rq.open( path);
        _pv.open( path + "!");
        QObject::connect( &_rq, qOverload<const QString&>( &ArnItem::changed), &_rq, [this]( const QString& txt) { rqTexts += txt; });
        QObject::connect( &_pv, qOverload<const QString&>( &ArnItem::changed), &_pv, [this]( const QString& txt) { pvTexts += txt; });
    }

    ArnItem  _rq;
    ArnItem  _pv;
    QStringList  rqTexts;
    QStringList  pvTexts;
};


void  UtWindow::init()
{
    _con = new Connector;
    _con->setCurHost("myHost");
    _con->setCurPort("2022");
    _set = new UtSettings;
}


void  UtWindow::cleanup()
{
    utCloseWindows();
    delete _set;
    delete _con;
}


//// Text is sent on the pipes and received text is shown
void  UtWindow::testTermInput()
{
    UtPipe  pipe("/@host/term/in");
    QPointer<TermWindow>  win = new TermWindow( _set, ConnectorPath( _con, "/@host/term/in"));
    win->show();
    QCOMPARE( win->windowTitle(), QString("Terminal /term/in @ myHost:2022"));
    QCOMPARE( utChild<QLineEdit>( win, "pipePath")->text(), QString("/term/in"));

    QLineEdit*  editRq = utChild<QLineEdit>( win, "lineEditRq");
    QLineEdit*  editPv = utChild<QLineEdit>( win, "lineEditPv");
    QTextEdit*  text   = utChild<QTextEdit>( win, "textEdit");
    QLabel*  rows      = utChild<QLabel>( win, "rowsLabel");

    QTest::keyClicks( editRq, "to rq");
    QTest::keyClick( editRq, Qt::Key_Return);
    QTRY_VERIFY( pipe.rqTexts.contains("to rq") || pipe.pvTexts.contains("to rq"));
    QVERIFY( editRq->text().isEmpty());
    QTest::keyClicks( editPv, "to pv");
    QTest::keyClick( editPv, Qt::Key_Return);
    QTRY_VERIFY( pipe.rqTexts.contains("to pv") || pipe.pvTexts.contains("to pv"));

    pipe._rq = QString("from rq");
    pipe._pv = QString("from pv");
    QTRY_VERIFY( text->toPlainText().contains("from rq"));
    QTRY_VERIFY( text->toPlainText().contains("from pv"));
    QVERIFY( rows->text().toInt() >= 2);

    QTest::mouseClick( utChild<QPushButton>( win, "clearButton"), Qt::LeftButton);
    QVERIFY( text->toPlainText().isEmpty());
    QCOMPARE( rows->text(), QString("0"));

    win->close();
    QTRY_VERIFY( !win);
}


//// Up and Down gives older and newer lines, separately for the two inputs
void  UtWindow::testTermHistory()
{
    TermWindow*  win = new TermWindow( _set, ConnectorPath( _con, "/@host/term/hist"));
    win->show();
    win->activateWindow();
    QVERIFY( QTest::qWaitForWindowActive( win));
    QLineEdit*  editRq = utChild<QLineEdit>( win, "lineEditRq");
    QLineEdit*  editPv = utChild<QLineEdit>( win, "lineEditPv");

    editRq->setFocus();
    for (const char* txt : {"one", "two", "two", ""}) {
        editRq->setText( txt);
        QTest::keyClick( editRq, Qt::Key_Return);
    }
    QTest::keyClick( editRq, Qt::Key_Up);
    QCOMPARE( editRq->text(), QString("two"));
    QTest::keyClick( editRq, Qt::Key_Up);
    QCOMPARE( editRq->text(), QString("one"));  // Same line is only saved once
    QTest::keyClick( editRq, Qt::Key_Up);
    QCOMPARE( editRq->text(), QString("one"));  // No older
    QTest::keyClick( editRq, Qt::Key_Down);
    QCOMPARE( editRq->text(), QString("two"));
    QTest::keyClick( editRq, Qt::Key_Down);
    QVERIFY( editRq->text().isEmpty());
    QTest::keyClick( editRq, Qt::Key_Down);
    QVERIFY( editRq->text().isEmpty());

    editPv->setFocus();
    QTest::keyClick( editPv, Qt::Key_Up);
    QVERIFY( editPv->text().isEmpty());
    editPv->setText("pv");
    QTest::keyClick( editPv, Qt::Key_Return);
    QTest::keyClick( editPv, Qt::Key_Up);
    QCOMPARE( editPv->text(), QString("pv"));

    utChild<QPushButton>( win, "clearButton")->setFocus();  // No history here
    QTest::keyClick( win, Qt::Key_Up);
    QTest::keyClick( win, Qt::Key_Down);
    QCOMPARE( editPv->text(), QString("pv"));
}


void  UtWindow::testTermFind()
{
    UtPipe  pipe("/@host/term/find");
    TermWindow*  win = new TermWindow( _set, ConnectorPath( _con, "/@host/term/find"));
    win->show();
    QTextEdit*  text = utChild<QTextEdit>( win, "textEdit");
    text->setPlainText("foo bar foo");
    text->moveCursor( QTextCursor::End);
    auto  pos = [text]() { return text->textCursor().selectionStart(); };

    UtDialogs  dialogs;
    dialogs.answer<QInputDialog>( []( QInputDialog* dialog) {
        dialog->setTextValue("foo");
        dialog->accept();
    });
    QTest::keyClick( win, Qt::Key_F, Qt::ControlModifier);  // Wraps to the start
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
    QCOMPARE( text->textCursor().selectedText(), QString("foo"));
    QCOMPARE( pos(), 0);

    QTest::keyClick( win, Qt::Key_F3);
    QCOMPARE( pos(), 8);
    QTest::keyClick( win, Qt::Key_G, Qt::ControlModifier);
    QCOMPARE( pos(), 0);
    QTest::keyClick( win, Qt::Key_F3, Qt::ShiftModifier);
    QCOMPARE( pos(), 8);
    QTest::keyClick( win, Qt::Key_G, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE( pos(), 0);

    dialogs.answer<QInputDialog>( []( QInputDialog* dialog) { dialog->reject(); });
    QTest::keyClick( win, Qt::Key_F, Qt::ControlModifier);
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
    QCOMPARE( pos(), 0);  // Not changed
}


//// The oldest rows are removed when there are more than the set max
void  UtWindow::testTermMaxRows()
{
    _set->setValue("set/maxRows", 20);
    UtPipe  pipe("/@host/term/rows");
    TermWindow*  win = new TermWindow( _set, ConnectorPath( _con, "/@host/term/rows"));
    win->show();
    QTextEdit*  text = utChild<QTextEdit>( win, "textEdit");
    for (int i = 0; i < 100; ++i)
        pipe._pv = QString("row%1").arg( i);
    QTRY_VERIFY( text->toPlainText().contains("row99"));
    QVERIFY( !text->toPlainText().contains("row0\n"));
    QVERIFY( text->document()->blockCount() <= 23);
    QVERIFY( text->isReadOnly());
}


//// The window goes away with its item
void  UtWindow::testTermItemDestroyed()
{
    QPointer<TermWindow>  term = new TermWindow( _set, ConnectorPath( _con, "/@host/term/gone"));
    QPointer<LogWindow>  log   = new LogWindow( _set, ConnectorPath( _con, "/@host/term/gone"));
    ArnM::destroyLinkLocal("/@host/term/gone");
    QTRY_VERIFY( !term);
    QTRY_VERIFY( !log);
}


//// Both directions are written to the file, with a mark for the direction
void  UtWindow::testLog()
{
    UtPipe  pipe("/@host/log/pipe");
    const QString  fileName = UtEnv::filePath("log.txt");
    _set->setValue("log/fileName", fileName);
    QPointer<LogWindow>  win = new LogWindow( _set, ConnectorPath( _con, "/@host/log/pipe"));
    win->show();
    QCOMPARE( win->windowTitle(), QString("Log /log/pipe @myHost"));
    QCOMPARE( utChild<QLineEdit>( win, "fileNameEdit")->text(), fileName);
    QLineEdit*  lines = utChild<QLineEdit>( win, "lines");

    pipe._pv = QString("not logged");
    QTest::qWait( 50);
    QPushButton*  start = utChild<QPushButton>( win, "startLogButton");
    QTest::mouseClick( start, Qt::LeftButton);
    QCOMPARE( lines->text(), QString("0"));
    pipe._rq = QString("rq text");
    pipe._pv = QString("pv text");
    QTRY_COMPARE( lines->text(), QString("2"));
    win->close();
    QTRY_VERIFY( !win);

    QFile  file( fileName);
    QVERIFY( file.open( QIODevice::ReadOnly | QIODevice::Text));
    QStringList  content = QString::fromUtf8( file.readAll()).split('\n');
    content.sort();
    QCOMPARE( content, QStringList({"", "<rq text", ">pv text"}));  // "<" is to the provider
}


void  UtWindow::testLogBrowse()
{
    LogWindow*  win = new LogWindow( _set, ConnectorPath( _con, "/@host/log/browse"));
    win->show();
    QLineEdit*  nameEdit = utChild<QLineEdit>( win, "fileNameEdit");
    QPushButton*  browse = utChild<QPushButton>( win, "browseButton");
    QPushButton*  start  = utChild<QPushButton>( win, "startLogButton");

    UtDialogs  dialogs;
    dialogs.answer<QFileDialog>( []( QFileDialog* dialog) { dialog->reject(); });
    QTest::mouseClick( browse, Qt::LeftButton);
    QVERIFY( nameEdit->text().isEmpty());
    QTest::mouseClick( start, Qt::LeftButton);  // No file name, nothing is started
    QVERIFY( utChild<QLineEdit>( win, "lines")->text() != "0");

    const QString  fileName = UtEnv::filePath("browse.txt");
    for (int i = 0; i < 2; ++i) {  // Second time uses the folder of the first
        dialogs.answer<QFileDialog>( utChooseFile( fileName));
        QTest::mouseClick( browse, Qt::LeftButton);
        QCOMPARE( nameEdit->text(), fileName);
    }
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));

    QTest::mouseClick( start, Qt::LeftButton);
    QTest::mouseClick( start, Qt::LeftButton);  // Restart
    QVERIFY( QFile::exists( fileName));
}


void  UtWindow::testCodeEdit()
{
    ArnM::setValue("/@host/code/text", QString("from arn"));
    QPointer<CodeWindow>  win = new CodeWindow( _set, ConnectorPath( _con, "/@host/code/text"));
    win->show();
    QCOMPARE( win->windowTitle(), QString("CodeEdit /code/text"));
    QTextEdit*  editor = utEditor( win);
    QVERIFY( editor);
    QCOMPARE( editor->toPlainText(), QString("from arn"));

    editor->setPlainText("edited");
    QCOMPARE( ArnM::valueString("/@host/code/text"), QString("from arn"));
    QTest::mouseClick( utChild<QPushButton>( win, "saveButton"), Qt::LeftButton);
    QCOMPARE( ArnM::valueString("/@host/code/text"), QString("edited"));

    ArnM::setValue("/@host/code/text", QString("changed"));
    QCOMPARE( editor->toPlainText(), QString("edited"));
    QTest::mouseClick( utChild<QPushButton>( win, "reLoadButton"), Qt::LeftButton);
    QCOMPARE( editor->toPlainText(), QString("changed"));

    win->close();
    QTRY_VERIFY( !win);
}


void  UtWindow::testCodeFindKeys()
{
    ArnM::setValue("/@host/code/find", QString("foo bar foo baz foo"));
    CodeWindow*  win = new CodeWindow( _set, ConnectorPath( _con, "/@host/code/find"));
    win->show();
    QTextEdit*  editor = utEditor( win);
    auto  pos = [editor]() { return editor->textCursor().selectionStart(); };

    UtDialogs  dialogs;
    dialogs.answer<QInputDialog>( []( QInputDialog* dialog) {
        dialog->setTextValue("foo");
        dialog->accept();
    });
    QTest::keyClick( win, Qt::Key_F, Qt::ControlModifier);
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
    QCOMPARE( editor->textCursor().selectedText(), QString("foo"));
    int  first = pos();
    QTest::keyClick( win, Qt::Key_F3);
    QCOMPARE( pos(), first + 8);
    QTest::keyClick( win, Qt::Key_F3, Qt::ShiftModifier);
    QCOMPARE( pos(), first);
    QTest::keyClick( win, Qt::Key_F5);  // Not used
    QCOMPARE( pos(), first);
}


void  UtWindow::testCodeFindButtons()
{
    ArnM::setValue("/@host/code/find", QString("foo bar foo"));
    CodeWindow*  win = new CodeWindow( _set, ConnectorPath( _con, "/@host/code/find"));
    win->show();
    QTextEdit*  editor = utEditor( win);
    QPushButton*  find = utChild<QPushButton>( win, "findButton");

    UtDialogs  dialogs;
    dialogs.answer<QInputDialog>( []( QInputDialog* dialog) { dialog->reject(); });
    QTest::mouseClick( find, Qt::LeftButton);
    QVERIFY( !editor->textCursor().hasSelection());

    dialogs.answer<QInputDialog>( []( QInputDialog* dialog) {
        dialog->setTextValue("foo");
        dialog->accept();
    });
    QTest::mouseClick( find, Qt::LeftButton);
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
    QCOMPARE( editor->textCursor().selectionStart(), 0);
    QTest::mouseClick( utChild<QPushButton>( win, "findNextButton"), Qt::LeftButton);
    QCOMPARE( editor->textCursor().selectionStart(), 8);
}


//// Html is viewed as a page, the source can be edited with "force text"
void  UtWindow::testCodeHtml()
{
    ArnM::setValue("/@host/code/page.html", QString("<b>bold</b>"));
    CodeWindow*  win = new CodeWindow( _set, ConnectorPath( _con, "/@host/code/page.html"));
    win->show();
    auto  current = [win]() {
        const QList<QTextEdit*>  edits = win->findChildren<QTextEdit*>();
        for (QTextEdit* edit : edits)
            if (edit->isVisible())  return edit;
        return static_cast<QTextEdit*>( nullptr);
    };
    QVERIFY( current());
    QCOMPARE( current()->toPlainText(), QString("bold"));
    QTest::mouseClick( utChild<QPushButton>( win, "saveButton"), Qt::LeftButton);
    QCOMPARE( ArnM::valueString("/@host/code/page.html"), QString("<b>bold</b>"));  // Source is kept

    utChild<QCheckBox>( win, "forceText")->click();
    QCOMPARE( current()->toPlainText(), QString("<b>bold</b>"));
    current()->setPlainText("<b>new</b>");
    QTest::mouseClick( utChild<QPushButton>( win, "saveButton"), Qt::LeftButton);
    QCOMPARE( ArnM::valueString("/@host/code/page.html"), QString("<b>new</b>"));
}


void  UtWindow::testCodeFiles()
{
    ArnM::setValue("/@host/code/file", QString("text to file"));
    CodeWindow*  win = new CodeWindow( _set, ConnectorPath( _con, "/@host/code/file"));
    win->show();
    QTextEdit*  editor  = utEditor( win);
    QPushButton*  saveFile = utChild<QPushButton>( win, "saveFileButton");
    QPushButton*  loadFile = utChild<QPushButton>( win, "loadFileButton");
    const QString  fileName = UtEnv::filePath("code.txt");
    auto  cancel = []( QFileDialog* dialog) { dialog->reject(); };

    UtDialogs  dialogs;
    dialogs.answer<QFileDialog>( cancel);
    QTest::mouseClick( saveFile, Qt::LeftButton);
    QVERIFY( !QFile::exists( fileName));
    dialogs.answer<QFileDialog>( utChooseFile( fileName));
    QTest::mouseClick( saveFile, Qt::LeftButton);
    QVERIFY( QFile::exists( fileName));

    editor->setPlainText("other");
    dialogs.answer<QFileDialog>( cancel);
    QTest::mouseClick( loadFile, Qt::LeftButton);
    QCOMPARE( editor->toPlainText(), QString("other"));
    dialogs.answer<QFileDialog>( utChooseFile( fileName));
    QTest::mouseClick( loadFile, Qt::LeftButton);
    QCOMPARE( editor->toPlainText(), QString("text to file"));
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
}


//// A file that can't be used gives a message
void  UtWindow::testCodeFileErrors()
{
    CodeWindow*  win = new CodeWindow( _set, ConnectorPath( _con, "/@host/code/file"));
    win->show();
    const QString  fileName = UtEnv::filePath("missing/file.txt");
    QStringList  messages;
    auto  noteMessage = [&messages]( QMessageBox* box) {
        messages += box->text();
        box->accept();
    };
    UtDialogs  dialogs;
    dialogs.answer<QMessageBox>( noteMessage);
    win->loadFile( fileName);
    dialogs.answer<QMessageBox>( noteMessage);
    win->saveFile( fileName);
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
    QCOMPARE( messages.size(), 2);
    QVERIFY( messages.at(0).contains("Cannot read file"));
    QVERIFY( messages.at(1).contains("Cannot write file"));
    QVERIFY( messages.at(1).contains( fileName));
}


//// The settings are shown, and saved when the window is closed
void  UtWindow::testSettingsValues()
{
    SettingsHandler  settings( _set);
    settings.readSettings();
    settings.d.userName = "before";
    QPointer<SettingsWindow>  win = new SettingsWindow( &settings);
    QVERIFY( win->isVisible());
    QCOMPARE( utChild<QLineEdit>( win, "userNameEdit")->text(), QString("before"));
    utChild<QLineEdit>( win, "userNameEdit")->setText("after");
    utChild<QLineEdit>( win, "contactEdit")->setText("contact");
    utChild<QLineEdit>( win, "locationEdit")->setText("location");
    utChild<QLineEdit>( win, "rowsEdit")->setText("123");
    utChild<QComboBox>( win, "encryptEdit")->setCurrentIndex( Arn::EncryptPolicy::PreferYes);
    QSpinBox*  secVer = utChild<QSpinBox>( win, "securityVerEdit");
    QSpinBox*  rounds = utChild<QSpinBox>( win, "loginKeyRoundsEdit");
    secVer->setValue( 1000);  // Limited to max
    rounds->setValue( 2000);
    win->close();
    QTRY_VERIFY( !win);

    SettingsHandler  saved( _set);
    saved.readSettings();
    QCOMPARE( saved.d.userName, QString("after"));
    QCOMPARE( saved.d.contact, QString("contact"));
    QCOMPARE( saved.d.location, QString("location"));
    QCOMPARE( saved.d.maxRows, 123);
    QCOMPARE( saved.d.encryptPol, int( Arn::EncryptPolicy::PreferYes));
    QCOMPARE( saved.d.securityVerMin, int( Arn::securityVerMax));
    QCOMPARE( saved.d.loginKeyRoundsMin, 2000);
}


//// The settings are saved in the same way by the Close button, the Esc key and accept()
void  UtWindow::testSettingsCloseButton()
{
    SettingsHandler  settings( _set);
    settings.readSettings();
    SettingsHandler  saved( _set);
    QPointer<SettingsWindow>  win = new SettingsWindow( &settings);
    utChild<QLineEdit>( win, "userNameEdit")->setText("by button");
    QTest::mouseClick( utChild<QDialogButtonBox>( win, "buttonBox")->button( QDialogButtonBox::Close), Qt::LeftButton);
    QTest::qWait( 1);
    saved.readSettings();
    QCOMPARE( saved.d.userName, QString("by button"));
    QVERIFY( !win);

    win = new SettingsWindow( &settings);
    utChild<QLineEdit>( win, "userNameEdit")->setText("by esc");
    QTest::keyClick( win, Qt::Key_Escape);
    QTest::qWait( 1);
    saved.readSettings();
    QCOMPARE( saved.d.userName, QString("by esc"));
    QVERIFY( !win);

    win = new SettingsWindow( &settings);
    utChild<QLineEdit>( win, "userNameEdit")->setText("by accept");
    win->accept();
    QTest::qWait( 1);
    saved.readSettings();
    QCOMPARE( saved.d.userName, QString("by accept"));
    QVERIFY( !win);
}


void  UtWindow::testSettingsHash()
{
    SettingsHandler  settings( _set);
    settings.readSettings();
    SettingsWindow*  win = new SettingsWindow( &settings);
    utChild<QLineEdit>( win, "passwordEdit")->setText("secret");
    utChild<QPushButton>( win, "generateButton")->click();
    QString  hash = utChild<QLineEdit>( win, "hashEdit")->text();
    QVERIFY( !hash.isEmpty());
    QCOMPARE( hash, ArnClient::passwordHash("secret"));
    win->close();
    QTest::qWait( 1);  // Closed before the settings are gone
}


void  UtWindow::testSettingsFont()
{
    SettingsHandler  settings( _set);
    settings.readSettings();
    SettingsWindow*  win = new SettingsWindow( &settings);
    UtDialogs  dialogs;
    dialogs.answer<QFontDialog>( []( QFontDialog* dialog) {
        QFont  font = dialog->currentFont();
        font.setPointSize( 17);
        dialog->setCurrentFont( font);
        dialog->accept();
    });
    utChild<QPushButton>( win, "fontButton")->click();
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
    QFont  font;
    QVERIFY( font.fromString( settings.d.font));
    QCOMPARE( font.pointSize(), 17);
    win->close();
    QTest::qWait( 1);
}


void  UtWindow::testChat()
{
    ChatServWindow  win( _set);
    QTextEdit*  text = utChild<QTextEdit>( &win, "textEdit");
    QLineEdit*  line = utChild<QLineEdit>( &win, "lineEdit");
    QSignalSpy  spyText( &win, SIGNAL(txtOutput(QString)));
    QSignalSpy  spyAbort( &win, SIGNAL(abortKillRequest()));

    win.addTxtNormal("normal");
    QVERIFY( !win.isVisible());
    win.addTxtPrio("important");
    QVERIFY( win.isVisible());  // Shown to the user
    QTest::keyClicks( line, "my text");
    QTest::keyClick( line, Qt::Key_Return);
    QCOMPARE( spyText.count(), 1);
    QCOMPARE( spyText.at(0).at(0).toString(), QString("my text"));
    QVERIFY( line->text().isEmpty());
    QCOMPARE( text->toPlainText(), QString("normal\nimportant\nmy text"));

    QTest::mouseClick( utChild<QPushButton>( &win, "abortKillButton"), Qt::LeftButton);
    QCOMPARE( spyAbort.count(), 1);
    QTest::mouseClick( utChild<QPushButton>( &win, "clearButton"), Qt::LeftButton);
    QVERIFY( text->toPlainText().isEmpty());
    win.addTxtNormal("x");
    win.reset();
    QVERIFY( text->toPlainText().isEmpty());
    QTest::mouseClick( utChild<QPushButton>( &win, "closeButton"), Qt::LeftButton);
    QVERIFY( !win.isVisible());
}


void  UtWindow::testLoginDialog_data()
{
    QTest::addColumn<int>("contextCode");
    QTest::addColumn<QString>("message");
    QTest::addColumn<bool>("isLogin");
    QTest::newRow("first")       << 0 << "Login to" << true;
    QTest::newRow("retry")       << 1 << "Login failed" << true;
    QTest::newRow("badPassword") << 2 << "not trusted" << false;
    QTest::newRow("noSupport")   << 3 << "don't support login" << false;
    QTest::newRow("badSequence") << 4 << "bad sequence" << false;
    QTest::newRow("unknown")     << 99 << "Unknown" << false;
}


//// With a fatal problem no login can be done
void  UtWindow::testLoginDialog()
{
    QFETCH( int, contextCode);
    QFETCH( QString, message);
    QFETCH( bool, isLogin);
    LoginDialog*  dialog = new LoginDialog( contextCode);
    QVERIFY( dialog->isVisible());
    QVERIFY( utChild<QLabel>( dialog, "messageLabel")->text().contains( message));
    QCOMPARE( utChild<QLineEdit>( dialog, "userEdit")->isEnabled(), isLogin);
    QCOMPARE( utChild<QLineEdit>( dialog, "passEdit")->isEnabled(), isLogin);
    QDialogButtonBox*  buttons = utChild<QDialogButtonBox>( dialog, "buttonBox");
    QCOMPARE( buttons->button( QDialogButtonBox::Ok) != nullptr, isLogin);
    QCOMPARE( buttons->button( QDialogButtonBox::Abort) != nullptr, !isLogin);
    if (!isLogin)  return;

    //// OK needs a user name
    QPushButton*  okButton = buttons->button( QDialogButtonBox::Ok);
    QLineEdit*  userEdit = utChild<QLineEdit>( dialog, "userEdit");
    QVERIFY( !okButton->isEnabled());
    userEdit->setText("me");
    QVERIFY( okButton->isEnabled());
    userEdit->clear();
    QVERIFY( !okButton->isEnabled());
}


void  UtWindow::testLoginDialogResult()
{
    QPointer<LoginDialog>  dialog = new LoginDialog( 0);
    QSignalSpy  spyFinished( dialog.data(), SIGNAL(finished(int)));
    utChild<QLineEdit>( dialog, "userEdit")->setText("me");
    utChild<QLineEdit>( dialog, "passEdit")->setText("secret");
    QDialogButtonBox*  buttons = utChild<QDialogButtonBox>( dialog, "buttonBox");
    QTest::mouseClick( buttons->button( QDialogButtonBox::Ok), Qt::LeftButton);
    QCOMPARE( spyFinished.count(), 1);
    QCOMPARE( spyFinished.at(0).at(0).toInt(), int( QDialog::Accepted));
    QVERIFY( dialog);
    QString  user, password;
    dialog->getResult( user, password);
    QCOMPARE( user, QString("me"));
    QCOMPARE( password, QString("secret"));
    QTest::qWait( 1);
    QVERIFY( !dialog);

    dialog = new LoginDialog( 0);
    QSignalSpy  spyFinished2( dialog.data(), SIGNAL(finished(int)));
    buttons = utChild<QDialogButtonBox>( dialog, "buttonBox");
    QTest::mouseClick( buttons->button( QDialogButtonBox::Cancel), Qt::LeftButton);
    QCOMPARE( spyFinished2.count(), 1);
    QCOMPARE( spyFinished2.at(0).at(0).toInt(), int( QDialog::Rejected));
    QTest::qWait( 1);
    QVERIFY( !dialog);
}


void  UtWindow::testQmlRun()
{
    _set->setValue("qmlRun/pos", QPoint( 123, 145));
    ArnM::setValue("/@host/qml/Main.qml",
                   QString("import QtQuick 2.0\nRectangle { width: 200; height: 100; objectName: \"fromArn\" }"));
    QPointer<QmlRunWindow>  win = new QmlRunWindow( _set, ConnectorPath( _con, "/@host/qml/Main.qml"));
    win->show();
    QCOMPARE( win->title(), QString("QmlRun /qml/Main.qml"));
    QCOMPARE( win->position(), QPoint( 123, 145));
    QTRY_COMPARE( win->status(), QQuickView::Ready);
    QVERIFY( win->rootObject());
    QCOMPARE( win->rootObject()->objectName(), QString("fromArn"));

    win->setPosition( 222, 233);
    win->close();
    QTRY_VERIFY( !win);
    QCOMPARE( _set->value("qmlRun/pos").toPoint(), QPoint( 222, 233));
}


//// Position and size are used again next time
void  UtWindow::testWindowPosSaved()
{
    const ConnectorPath  path( _con, "/@host/pos/item");
    const QList<std::function<QWidget*()>>  creators = {
        [&]() { return new TermWindow( _set, path); },
        [&]() { return new LogWindow( _set, path); },
        [&]() { return new CodeWindow( _set, path); },
        [&]() { return new ChatServWindow( _set); }
    };
    for (const std::function<QWidget*()>& create : creators) {
        QWidget*  win = create();
        win->move( 31, 42);
        win->resize( 710, 520);
        win->show();
        win->close();
        win = create();
        QCOMPARE( win->pos(), QPoint( 31, 42));
        QCOMPARE( win->size(), QSize( 710, 520));
        win->deleteLater();
    }
}


//// The Esc key closes the window in the same way as its window button
void  UtWindow::testEscKey()
{
    const ConnectorPath  path( _con, "/@host/esc/item");
    auto  test = [this]( QWidget* window, const QString& settingsName) {
        QPointer<QWidget>  win = window;
        win->move( 31, 42);
        win->show();
        QTest::keyClick( win, Qt::Key_Escape);
        QTest::qWait( 1);
        QVERIFY2( !win, qPrintable( settingsName));
        QCOMPARE( _set->value( settingsName + "/pos").toPoint(), QPoint( 31, 42));
    };
    test( new TermWindow( _set, path), "term");
    test( new LogWindow( _set, path), "log");
    test( new CodeWindow( _set, path), "codeEdit");
}


//// Logging to the file ends with the Esc key
void  UtWindow::testEscKeyLog()
{
    UtPipe  pipe("/@host/esc/log");
    const QString  fileName = UtEnv::filePath("esc.txt");
    _set->setValue("log/fileName", fileName);
    LogWindow*  win = new LogWindow( _set, ConnectorPath( _con, "/@host/esc/log"));
    win->show();
    QTest::mouseClick( utChild<QPushButton>( win, "startLogButton"), Qt::LeftButton);
    pipe._pv = QString("before");
    QTRY_COMPARE( utChild<QLineEdit>( win, "lines")->text(), QString("1"));
    QTest::keyClick( win, Qt::Key_Escape);
    pipe._pv = QString("after");
    QTest::qWait( 50);
    utCloseWindows();  // A window still alive writes the rest to the file

    QFile  file( fileName);
    QVERIFY( file.open( QIODevice::ReadOnly | QIODevice::Text));
    QCOMPARE( QString::fromUtf8( file.readAll()), QString(">before\n"));
}


QObject*  newUtWindow()  { return new UtWindow; }

#include "UtWindow.moc"

// Tests of the main window connection: connect, login, encryption, lost server, chat and kill

#include "../common/UtMain.hpp"
#include "ChatServWindow.hpp"
#include "DiscoverWindow.hpp"
#include <ArnInc/Arn.hpp>
#include <QDialogButtonBox>
#include <QGraphicsEffect>
#include <QLabel>
#include <QMessageBox>
#include <QSslSocket>
#include <QTcpServer>
#include <QTextEdit>


class UtConnect : public QObject
{
    Q_OBJECT
private slots:
    void  initTestCase();
    void  init();
    void  testConnect();
    void  testSettingsUsed();
    void  testConnectRefused();
    void  testLogin();
    void  testLoginRetry();
    void  testLoginCancel();
    void  testLoginCancelReconnect();
    void  testLoginCancelFilter();
    void  testLoginClose();
    void  testLoginServerLost();
    void  testEncrypted();
    void  testEncryptMismatch();
    void  testReconnect();
    void  testChat();
    void  testKill();
    void  testDiscoverCancel();
    void  testWindowSettings();
};


//// Use the buttons of the login dialog
static bool  utLogin( const QString& user, const QString& password, const QString& message = QString())
{
    LoginDialog*  dialog = utWindow<LoginDialog>();
    if (!dialog)  return false;
    if (!utChild<QLabel>( dialog, "messageLabel")->text().contains( message))  return false;
    utChild<QLineEdit>( dialog, "userEdit")->setText( user);
    utChild<QLineEdit>( dialog, "passEdit")->setText( password);
    utChild<QDialogButtonBox>( dialog, "buttonBox")->button( QDialogButtonBox::Ok)->click();
    QTest::qWait( 1);  // Let the dialog be deleted
    return true;
}


static bool  utLoginCancel()
{
    LoginDialog*  dialog = utWindow<LoginDialog>();
    if (!dialog)  return false;
    utChild<QDialogButtonBox>( dialog, "buttonBox")->button( QDialogButtonBox::Cancel)->click();
    QTest::qWait( 1);
    return true;
}


void  UtConnect::initTestCase()
{
    if (!UtEnv::isSettingsIsolated())
        QSKIP("The settings of the user would be changed on this platform");
}


void  UtConnect::init()
{
    UtMain::clearSettings();
}


void  UtConnect::testConnect()
{
    UtServer  server;
    QVERIFY( server.start());
    UtMain  main;
    QVERIFY( main.win.windowTitle().startsWith("Arn Browser"));
    QCOMPARE( main.edit("hostEdit")->text(), QString("localhost"));  // Default
    QCOMPARE( utChild<QSpinBox>( &main.win, "portEdit")->value(), int( Arn::defaultTcpPort));
    QVERIFY( !main.view->isEnabled());
    QVERIFY( !main.button("releaseButton")->isEnabled());
    QVERIFY( !main.button("chatButton")->isVisible());

    QVERIFY( main.connectTo( server.port()));
    QVERIFY( main.button("connectStat")->isVisible());
    QVERIFY( main.button("connectStat")->isChecked());
    QVERIFY( main.button("chatButton")->isVisible());
    QVERIFY( main.button("releaseButton")->isEnabled());
    QVERIFY( main.button("vcsButton")->isEnabled());
    QVERIFY( !main.button("discoverButton")->isVisible());
    QVERIFY( !main.edit("hostEdit")->isEnabled());
    QVERIFY( !utChild<QLabel>( &main.win, "encryptStat")->isVisible());
    QVERIFY( main.index("/test/").isValid());
    QSettings  settings("MicTron", "ArnBrowser");
    QCOMPARE( settings.value("connect/host").toString(), QString("127.0.0.1"));
    QCOMPARE( settings.value("connect/port").toInt(), server.port());

    main.click("connectButton");  // Disconnect
    QTRY_VERIFY( main.button("discoverButton")->isVisible());
    QVERIFY( main.edit("hostEdit")->isEnabled());
    QVERIFY( !main.button("connectStat")->isVisible());
    QVERIFY( !main.button("releaseButton")->isEnabled());
    QVERIFY( !main.button("connectButton")->isChecked());
    QTRY_COMPARE( main.model()->rowCount( QModelIndex()), 0);

    main.click("connectButton");  // Connect again
    QVERIFY( main.waitTree());
}


void  UtConnect::testSettingsUsed()
{
    {
        QSettings  settings("MicTron", "ArnBrowser");
        settings.setValue("connect/host", "some.host");
        settings.setValue("connect/port", 4321);
        settings.setValue("main/viewHidden", true);
        settings.setValue("main/hideBidir", false);
    }
    UtMain  main;
    QCOMPARE( main.edit("hostEdit")->text(), QString("some.host"));
    QCOMPARE( utChild<QSpinBox>( &main.win, "portEdit")->value(), 4321);
    QVERIFY( main.button("viewHidden")->isChecked());
    QVERIFY( !main.button("hideBidir")->isChecked());
}


//// No server gives a message, and a new try can be done
void  UtConnect::testConnectRefused()
{
    int  port;
    {
        QTcpServer  unused;  // Find a port that is free
        QVERIFY( unused.listen( QHostAddress::LocalHost));
        port = unused.serverPort();
    }
    UtMain  main;
    UtDialogs  dialogs;
    QString  message;
    dialogs.answer<QMessageBox>( [&message]( QMessageBox* box) {
        message = box->text();
        box->accept();
    });
    main.startConnect( port);
    QTRY_COMPARE( message, QString("Can not Connect to Host"));
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
    QVERIFY( !main.button("connectButton")->isChecked());
    QVERIFY( main.button("connectButton")->isEnabled());
    QVERIFY( main.edit("hostEdit")->isEnabled());
}


void  UtConnect::testLogin()
{
    UtServer  server;
    QVERIFY( server.start( {"--login"}));
    UtMain  main;
    main.startConnect( server.port());
    QVERIFY( utLogin("user", "pass", "Login to ARN server"));
    QVERIFY( main.waitTree());
    QVERIFY( !utWindow<LoginDialog>( 100));
    QVERIFY( main.button("manageButton")->isVisible());
}


//// A wrong password gives a new try
void  UtConnect::testLoginRetry()
{
    UtServer  server;
    QVERIFY( server.start( {"--login"}));
    UtMain  main;
    main.startConnect( server.port());
    QVERIFY( utLogin("user", "wrong"));
    QVERIFY( utLogin("user", "pass", "Login failed"));
    QVERIFY( main.waitTree());
}


//// Only what is free to all is shown after a cancelled login
void  UtConnect::testLoginCancel()
{
    UtServer  server;
    QVERIFY( server.start( {"--login"}));
    UtMain  main;
    main.startConnect( server.port());
    QVERIFY( utLoginCancel());
    QTRY_VERIFY( main.index("/free/").isValid());
    QVERIFY( main.button("connectStat")->isChecked());
    QVERIFY( !main.button("releaseButton")->isEnabled());
    QVERIFY( !main.button("vcsButton")->isEnabled());
    QVERIFY( !main.index("/test/").isValid());
    QVERIFY( main.expandTo("/free/readme").isValid());

    main.click("connectButton");  // Disconnect and login
    QTRY_VERIFY( main.button("discoverButton")->isVisible());
    QTRY_VERIFY( main.button("connectButton")->isEnabled());
    main.click("connectButton");
    QVERIFY( utLogin("user", "pass"));
    QVERIFY( main.waitTree());
}


//// The free folders are synced again when the server comes back, without a new login dialog
void  UtConnect::testLoginCancelReconnect()
{
    const QString  readme = "/@host/free/readme";
    UtServer  server;
    QVERIFY( server.start( {"--login"}));
    const int  port = server.port();
    UtMain  main;
    main.startConnect( port);
    QVERIFY( utLoginCancel());
    QVERIFY( main.expandTo("/free/readme").isValid());
    QTRY_COMPARE( ArnM::valueString( readme), QString("free for all"));

    server.stop();
    QVERIFY( server.start( {"--login", "--port", QString::number( port), "--readme", "changed"}));
    QTRY_COMPARE_WITH_TIMEOUT( ArnM::valueString( readme), QString("changed"), 10000);
    QVERIFY( !utWindow<LoginDialog>( 100));
}


//// The filter ends also when the server denies access to the folders, then it's used in the view
void  UtConnect::testLoginCancelFilter()
{
    UtServer  server;
    QVERIFY( server.start( {"--login"}));
    UtMain  main;
    main.startConnect( server.port());
    QVERIFY( utLoginCancel());
    QTRY_VERIFY( main.isShown("/free/"));
    main.filter("nomatch");
    QTRY_VERIFY( !main.isShown("/free/"));
    main.filter("");
    QTRY_VERIFY( main.isShown("/free/"));
}


//// The window button of the login dialog works as Cancel, then it's possible to login again
void  UtConnect::testLoginClose()
{
    UtServer  server;
    QVERIFY( server.start( {"--login"}));
    UtMain  main;
    main.startConnect( server.port());
    LoginDialog*  dialog = utWindow<LoginDialog>();
    QVERIFY( dialog);
    dialog->close();
    QTRY_VERIFY( main.index("/free/").isValid());
    QVERIFY( main.button("connectStat")->isChecked());

    main.click("connectButton");  // Disconnect and login
    QTRY_VERIFY( main.button("discoverButton")->isVisible());
    QTRY_VERIFY( main.button("connectButton")->isEnabled());
    main.click("connectButton");
    QVERIFY( utLogin("user", "pass"));
    QVERIFY( main.waitTree());
}


//// The connection is lost while the login dialog is open
void  UtConnect::testLoginServerLost()
{
    UtServer  server;
    QVERIFY( server.start( {"--login"}));
    UtMain  main;
    main.startConnect( server.port());
    QVERIFY( utWindow<LoginDialog>());
    server.stop();
    QTest::qWait( 100);
    QVERIFY( utLogin("user", "pass"));
    QTRY_VERIFY( main.button("connectButton")->isEnabled());

    main.click("connectButton");  // Gives up, never got connected
    QTRY_VERIFY( main.button("discoverButton")->isVisible());
    QVERIFY( main.edit("hostEdit")->isEnabled());
    QVERIFY( !main.button("connectButton")->isChecked());
}


void  UtConnect::testEncrypted()
{
    if (!QSslSocket::supportsSsl())
        QSKIP("No SSL support");
    UtServer  server;
    QVERIFY( server.start( {"--encrypt"}));
    UtMain  main;
    QVERIFY( main.connectTo( server.port()));
    QLabel*  stat = utChild<QLabel>( &main.win, "encryptStat");
    QVERIFY( stat->isVisible());
    QVERIFY( stat->toolTip().startsWith("Encrypted"));
}


//// Server and client don't agree about encryption
void  UtConnect::testEncryptMismatch()
{
    if (!QSslSocket::supportsSsl())
        QSKIP("No SSL support");
    QSettings("MicTron", "ArnBrowser").setValue("set/encryptPolicy", int( Arn::EncryptPolicy::Refuse));
    UtServer  server;
    QVERIFY( server.start( {"--encrypt"}));
    UtMain  main;
    UtDialogs  dialogs;
    QString  message;
    dialogs.answer<QMessageBox>( [&message]( QMessageBox* box) {
        message = box->informativeText();
        box->accept();
    });
    main.startConnect( server.port());
    QTRY_VERIFY( message.contains("Encryption policy"));
    QTRY_VERIFY( main.button("connectButton")->isEnabled());
    QVERIFY( !main.button("connectButton")->isChecked());
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
}


//// A lost server is connected again when it is back, the tree is kept
void  UtConnect::testReconnect()
{
    UtServer  server;
    QVERIFY( server.start());
    UtMain  main;
    QVERIFY( main.connectTo( server.port()));
    server.stop();
    QTRY_VERIFY( !main.button("connectStat")->isChecked());
    QVERIFY( main.button("connectButton")->isChecked());
    QVERIFY( main.index("/test/").isValid());

    UtServer  server2;
    QVERIFY( server2.start( {"--port", QString::number( server.port())}));
    QTRY_VERIFY_WITH_TIMEOUT( main.button("connectStat")->isChecked(), 10000);
    QVERIFY( main.index("/test/").isValid());
}


void  UtConnect::testChat()
{
    UtServer  server;
    QVERIFY( server.start());
    UtMain  main;
    QVERIFY( main.connectTo( server.port()));
    ChatServWindow*  chat = main.win.findChild<ChatServWindow*>();
    QVERIFY( chat);
    QTextEdit*  text = utChild<QTextEdit>( chat, "textEdit");
    QGraphicsEffect*  effect = main.button("chatButton")->graphicsEffect();
    ArnItem  serverChat("/@host/server/chat");
    ArnItem  serverAbort("/@host/server/abortKill");
    ArnItem  serverCmd("/@host/server/cmd");
    QTRY_COMPARE( serverCmd.toString(), QString("none"));  // Value from the server
    QTRY_COMPARE( serverChat.toString(), QString("none"));

    //// The button blinks at a normal message
    QVERIFY( !effect->isEnabled());
    serverCmd = QString("chat first");
    QTRY_VERIFY( text->toPlainText().contains("first"));
    QVERIFY( !chat->isVisible());
    QVERIFY( effect->isEnabled());
    serverCmd = QString("chat second");
    QTRY_VERIFY( text->toPlainText().contains("second"));
    QTest::qWait( 50);  // Let it blink
    main.click("chatButton");
    QVERIFY( chat->isVisible());
    QVERIFY( !effect->isEnabled());

    utChild<QLineEdit>( chat, "lineEdit")->setText("hello server");
    QTest::keyClick( utChild<QLineEdit>( chat, "lineEdit"), Qt::Key_Return);
    QTRY_COMPARE( serverChat.toString(), QString("hello server"));
    QTest::mouseClick( utChild<QPushButton>( chat, "abortKillButton"), Qt::LeftButton);
    QTRY_COMPARE( serverAbort.toInt(), 1);

    //// An important message shows the window
    main.click("chatButton");
    QVERIFY( !chat->isVisible());
    serverCmd = QString("prio important");
    QTRY_VERIFY( chat->isVisible());
    QVERIFY( text->toPlainText().contains("important"));
}


//// The server disconnects the client
void  UtConnect::testKill()
{
    UtServer  server;
    QVERIFY( server.start());
    UtMain  main;
    QVERIFY( main.connectTo( server.port()));
    {
        ArnItem  serverCmd("/@host/server/cmd");
        QTRY_COMPARE( serverCmd.toString(), QString("none"));
        serverCmd = QString("kill");
        QTRY_VERIFY( !main.button("connectButton")->isChecked());
    }
    QTRY_VERIFY( main.button("connectButton")->isEnabled());
    QVERIFY( main.button("discoverButton")->isVisible());
}


void  UtConnect::testDiscoverCancel()
{
    UtMain  main;
    UtDialogs  dialogs;
    dialogs.answer<DiscoverWindow>( []( DiscoverWindow* win) {
        utChild<QPushButton>( win, "cancelButton")->click();
    });
    main.click("discoverButton");
    dialogs.answer<DiscoverWindow>( []( DiscoverWindow* win) {
        QTest::keyClick( win, Qt::Key_Escape);
    });
    main.click("discoverButton");
    QVERIFY2( dialogs.isAllDone(), qPrintable( dialogs.unexpected().join(", ")));
    QVERIFY( !main.button("connectButton")->isChecked());
}


void  UtConnect::testWindowSettings()
{
    {
        UtMain  main;
        main.win.move( 31, 42);
        main.win.resize( 1010, 720);
        main.button("viewHidden")->click();
    }
    UtMain  main;
    QCOMPARE( main.win.pos(), QPoint( 31, 42));
    QCOMPARE( main.win.size(), QSize( 1010, 720));
    QVERIFY( main.button("viewHidden")->isChecked());
}


QObject*  newUtConnect()  { return new UtConnect; }

#include "UtConnect.moc"

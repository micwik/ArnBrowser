// Tests of the Discover window. The test advertises services itself, with a running mDNS daemon.

#include "../common/UtMain.hpp"
#include "DiscoverWindow.hpp"
#include <ArnInc/ArnDiscover.hpp>
#include <QCoreApplication>
#include <QLabel>
#include <QListWidget>
#include <QRadioButton>


class UtDiscover : public QObject
{
    Q_OBJECT
private slots:
    void  initTestCase();
    void  cleanupTestCase();
    void  init();
    void  cleanup();
    void  testFilterType();
    void  testFilterGroup();
    void  testServiceInfo();
    void  testServiceRemoved();
    void  testConnectButton();
    void  testBrowseError();
    void  testSettings();
    void  testEscKey();
    void  testMainConnect();

private:
    DiscoverWindow*  newWindow();
    int  findService( DiscoverWindow* win, const QString& name);

    ArnDiscoverAdvertise*  _server = nullptr;  // Advertised server
    ArnDiscoverAdvertise*  _client = nullptr;  // Advertised client
    QString  _serverName;
    QString  _clientName;
    UtSettings*  _set = nullptr;
};


//// Name that is unique on the network, the process id is used as others can run the same test
static QString  utServiceName( const QString& part)
{
    static int  num = 0;
    return QString("UtArnBrowser-%1-%2-%3").arg( part).arg( QCoreApplication::applicationPid()).arg( ++num);
}


//// Advertise a service, false if there is no mDNS daemon (registration failed or timed out)
static bool  utAdvertise( ArnDiscoverAdvertise* adv, ArnDiscover::Type type, const QString& name, int port)
{
    QSignalSpy  spyChg( adv, SIGNAL(serviceChanged(QString)));
    QSignalSpy  spyErr( adv, SIGNAL(serviceChangeError(int)));
    adv->advertiseService( type, name, port);
    (void) QTest::qWaitFor( [&]() { return spyChg.count() + spyErr.count() > 0; }, 3000);
    return !spyChg.isEmpty();
}


void  UtDiscover::initTestCase()
{
    _serverName = utServiceName("server");
    _clientName = utServiceName("client");
    _server = new ArnDiscoverAdvertise;
    _server->addGroup("utGroup");
    _server->addCustomProperty("utKey", "utVal");
    if (!utAdvertise( _server, ArnDiscover::Type::Server, _serverName, 4331))
        QSKIP("No mDNS daemon, advertise failed");
    _client = new ArnDiscoverAdvertise;
    if (!utAdvertise( _client, ArnDiscover::Type::Client, _clientName, 4332))
        QSKIP("No mDNS daemon, advertise failed");
}


void  UtDiscover::cleanupTestCase()
{
    delete _server;
    delete _client;
    _server = nullptr;
    _client = nullptr;
}


void  UtDiscover::init()
{
    _set = new UtSettings;
}


void  UtDiscover::cleanup()
{
    utCloseWindows();
    delete _set;
}


DiscoverWindow*  UtDiscover::newWindow()
{
    DiscoverWindow*  win = new DiscoverWindow( _set);
    win->show();
    return win;
}


//// Row in the list, waits for it. Negative when it doesn't come.
int  UtDiscover::findService( DiscoverWindow* win, const QString& name)
{
    QListWidget*  list = utChild<QListWidget>( win, "serviceTabView");
    int  row = -1;
    (void) QTest::qWaitFor( [&]() {
        for (row = list->count() - 1; row >= 0; --row)
            if (list->item( row)->text() == name)  return true;
        return false;
    }, 5000);
    return row;
}


//// Only services of the selected type are listed
void  UtDiscover::testFilterType()
{
    DiscoverWindow*  win = newWindow();
    QListWidget*  list = utChild<QListWidget>( win, "serviceTabView");
    auto  has = [list]( const QString& name) {
        return !list->findItems( name, Qt::MatchExactly).isEmpty();
    };

    utChild<QRadioButton>( win, "filterAllButton")->click();
    QVERIFY( !utChild<QLineEdit>( win, "groupEdit")->isEnabled());
    QVERIFY( findService( win, _serverName) >= 0);
    QVERIFY( findService( win, _clientName) >= 0);

    utChild<QRadioButton>( win, "filterServerButton")->click();
    QVERIFY( findService( win, _serverName) >= 0);
    QTest::qWait( 300);
    QVERIFY( !has( _clientName));

    utChild<QRadioButton>( win, "filterClientButton")->click();
    QVERIFY( findService( win, _clientName) >= 0);
    QTest::qWait( 300);
    QVERIFY( !has( _serverName));
}


//// Only services in the given group are listed, the group is used after Enter
void  UtDiscover::testFilterGroup()
{
    DiscoverWindow*  win = newWindow();
    QListWidget*  list  = utChild<QListWidget>( win, "serviceTabView");
    QLineEdit*  group = utChild<QLineEdit>( win, "groupEdit");
    utChild<QRadioButton>( win, "filterGroupButton")->click();
    QVERIFY( group->isEnabled());
    QTest::qWait( 300);
    QCOMPARE( list->count(), 0);  // No group given

    group->setText("utGroup");
    QTest::keyClick( group, Qt::Key_Return);
    QVERIFY( findService( win, _serverName) >= 0);
    QTest::qWait( 300);
    QVERIFY( list->findItems( _clientName, Qt::MatchExactly).isEmpty());

    group->setText("notUsed");
    emit group->editingFinished();  // Left without Enter
    QCOMPARE( group->text(), QString("utGroup"));
}


//// The selected service is resolved and shown
void  UtDiscover::testServiceInfo()
{
    DiscoverWindow*  win = newWindow();
    utChild<QRadioButton>( win, "filterServerButton")->click();
    QVERIFY( !utChild<QPushButton>( win, "connectButton")->isEnabled());
    int  row = findService( win, _serverName);
    QVERIFY( row >= 0);
    utChild<QListWidget>( win, "serviceTabView")->setCurrentRow( row);
    QVERIFY( utChild<QPushButton>( win, "connectButton")->isEnabled());
    QTRY_COMPARE_WITH_TIMEOUT( utChild<QLabel>( win, "hostPortValue")->text(), QString("4331"), 8000);
    QTRY_VERIFY_WITH_TIMEOUT( !utChild<QLabel>( win, "hostIpValue")->text().isEmpty(), 8000);
    QVERIFY( !utChild<QLabel>( win, "hostNameValue")->text().isEmpty());
    QCOMPARE( utChild<QLabel>( win, "discoverTypeValue")->text(), QString("Server"));
    QListWidget*  properties = utChild<QListWidget>( win, "propertyTabView");
    QCOMPARE( properties->findItems("utKey = utVal", Qt::MatchExactly).size(), 1);

    QString  hostName, hostAddr;
    quint16  port = 0;
    win->getResult( hostName, port, hostAddr);
    QCOMPARE( int( port), 4331);
    QCOMPARE( hostName, utChild<QLabel>( win, "hostNameValue")->text());
    QCOMPARE( hostAddr, utChild<QLabel>( win, "hostIpValue")->text());
}


void  UtDiscover::testServiceRemoved()
{
    const QString  name = utServiceName("gone");
    ArnDiscoverAdvertise*  adv = new ArnDiscoverAdvertise;
    QVERIFY( utAdvertise( adv, ArnDiscover::Type::Server, name, 4333));
    DiscoverWindow*  win = newWindow();
    utChild<QRadioButton>( win, "filterServerButton")->click();
    bool  isFound = findService( win, name) >= 0;
    delete adv;
    QVERIFY( isFound);
    QListWidget*  list = utChild<QListWidget>( win, "serviceTabView");
    QTRY_VERIFY( list->findItems( name, Qt::MatchExactly).isEmpty());
    QVERIFY( findService( win, _serverName) >= 0);
}


void  UtDiscover::testConnectButton()
{
    QPointer<DiscoverWindow>  win = newWindow();
    utChild<QRadioButton>( win, "filterServerButton")->click();
    int  row = findService( win, _serverName);
    QVERIFY( row >= 0);
    QMetaObject::invokeMethod( win.data(), "on_connectButton_clicked");  // E.g. Enter, nothing selected
    QVERIFY( win->isVisible());
    utChild<QListWidget>( win, "serviceTabView")->setCurrentRow( row);
    QTest::mouseClick( utChild<QPushButton>( win, "connectButton"), Qt::LeftButton);
    QVERIFY( !win->isVisible());
    QCOMPARE( win->result(), int( QDialog::Accepted));
    QTRY_VERIFY( !win);
}


void  UtDiscover::testBrowseError()
{
    DiscoverWindow*  win = newWindow();
    UtMsgCatch  msg;
    QMetaObject::invokeMethod( win, "onBrowseError", Q_ARG( int, -5));
    QVERIFY( msg.contains("Browse Error code= -5"));
}


void  UtDiscover::testSettings()
{
    QPointer<DiscoverWindow>  win = newWindow();
    win->move( 31, 42);
    utChild<QLineEdit>( win, "groupEdit")->setText("myGroup");
    win->close();
    QTRY_VERIFY( !win);
    win = newWindow();
    QCOMPARE( win->pos(), QPoint( 31, 42));
    QCOMPARE( utChild<QLineEdit>( win, "groupEdit")->text(), QString("myGroup"));
}


//// The Esc key closes the window in the same way as its window button
void  UtDiscover::testEscKey()
{
    QPointer<DiscoverWindow>  win = newWindow();
    win->move( 31, 42);
    QTest::keyClick( win, Qt::Key_Escape);
    QTest::qWait( 1);
    QVERIFY( !win);
    QCOMPARE( _set->value("discover/pos").toPoint(), QPoint( 31, 42));
}


//// The main window connects to the server selected in the Discover window
void  UtDiscover::testMainConnect()
{
    if (!UtEnv::isSettingsIsolated())
        QSKIP("The settings of the user would be changed on this platform");
    UtMain::clearSettings();
    UtServer  server;
    QVERIFY( server.start());
    const QString  name = utServiceName("main");
    ArnDiscoverAdvertise  adv;
    QVERIFY( utAdvertise( &adv, ArnDiscover::Type::Server, name, server.port()));

    UtMain  main;
    bool  isChosen = false;
    UtDialogs  dialogs;
    dialogs.answer<DiscoverWindow>( [&]( DiscoverWindow* win) {
        utChild<QRadioButton>( win, "filterServerButton")->click();
        int  row = findService( win, name);
        if (row >= 0) {
            utChild<QListWidget>( win, "serviceTabView")->setCurrentRow( row);
            QLabel*  ip = utChild<QLabel>( win, "hostIpValue");
            isChosen = QTest::qWaitFor( [ip]() { return !ip->text().isEmpty(); }, 5000);
        }
        utChild<QPushButton>( win, isChosen ? "connectButton" : "cancelButton")->click();
    });
    //// The server is on loopback only, so there can be a message about no contact
    dialogs.answer<QDialog>( []( QDialog* box) { box->accept(); });
    main.click("discoverButton");
    QVERIFY( isChosen);
    QCOMPARE( utChild<QSpinBox>( &main.win, "portEdit")->value(), server.port());
    QVERIFY( !main.edit("hostEdit")->text().isEmpty());
    QTRY_VERIFY_WITH_TIMEOUT( main.isConnected() || !main.button("connectButton")->isChecked(), 8000);
}


QObject*  newUtDiscover()  { return new UtDiscover; }

#include "UtDiscover.moc"

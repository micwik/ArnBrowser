// Tests of the helper classes: Math, ScreenUtil, Connector, SettingsHandler and MTextEdit

#include "../common/UtestCommon.hpp"
#include "Math.hpp"
#include "ScreenUtil.hpp"
#include "Connector.hpp"
#include "SettingsHandler.hpp"
#include "MTextEdit.hpp"
#include <ArnInc/Arn.hpp>
#include <QScreen>
#include <QGuiApplication>


class UtHelper : public QObject
{
    Q_OBJECT
private slots:
    void  testMath();
    void  testVisiblePos();
    void  testConnector();
    void  testConnectorPath();
    void  testSettingsDefault();
    void  testSettingsSaved();
    void  testSettingsLimits();
    void  testTextEditFind();
    void  testTextEditHtml();
};


void  UtHelper::testMath()
{
    QCOMPARE( Math::mod( 7, 3), 1);
    QCOMPARE( Math::mod( -1, 3), 2);
    QCOMPARE( Math::mod( -3, 3), 0);
    QCOMPARE( Math::mod( -7, -3), -1);

    QCOMPARE( Math::circVal( 5, 0, 4), 1);
    QCOMPARE( Math::circVal( 9, 10, 20), 19);
    QCOMPARE( Math::circVal( 15, 10, 20), 15);

    QCOMPARE( Math::minLim( 1, 3), 3);
    QCOMPARE( Math::minLim( 5, 3), 5);
    QCOMPARE( Math::maxLim( 1, 3), 1);
    QCOMPARE( Math::maxLim( 5, 3), 3);
    QCOMPARE( Math::rangeLim( 1, 2, 4), 2);
    QCOMPARE( Math::rangeLim( 3, 2, 4), 3);
    QCOMPARE( Math::rangeLim( 5, 2, 4), 4);
}


//// A saved window position is kept when the title bar can be reached, otherwise it is moved
void  UtHelper::testVisiblePos()
{
    const QRect  geo = QGuiApplication::primaryScreen()->availableGeometry();
    const QSize  size( 200, 100);

    QPoint  inside = geo.topLeft() + QPoint( 50, 60);
    QCOMPARE( ScreenUtil::visiblePos( inside, size), inside);

    //// Partly outside, but the title bar can still be grabbed
    QPoint  partly( geo.left() - 100, geo.top() + 10);
    QCOMPARE( ScreenUtil::visiblePos( partly, size), partly);

    //// Title bar above the screen
    QPoint  above( geo.left() + 50, geo.top() - 60);
    QCOMPARE( ScreenUtil::visiblePos( above, size), QPoint( geo.left() + 50, geo.top()));

    //// Not on any screen
    QPoint  far( geo.right() + 5000, geo.bottom() + 5000);
    QRect  moved( ScreenUtil::visiblePos( far, size), size);
    QVERIFY( geo.contains( moved));
}


void  UtHelper::testConnector()
{
    Connector  con;
    QCOMPARE( con.toLocalPath("/test/value"), QString("/@host/test/value"));
    QCOMPARE( con.toLocalPath("/@host/test/value"), QString("/@host/test/value"));
    QCOMPARE( con.toNormPath("/@host/test/value"), QString("/test/value"));

    con.setCurHost("myHost");
    con.setCurPort("2022");
    QCOMPARE( con.curHost(), QString("myHost"));
    QCOMPARE( con.curPort(), QString("2022"));
}


void  UtHelper::testConnectorPath()
{
    Connector  con;
    con.setCurHost("myHost");
    con.setCurPort("2022");

    ConnectorPath  conPath( &con, "/@host/test/value");
    QCOMPARE( conPath.localPath(), QString("/@host/test/value"));
    QCOMPARE( conPath.normPath(), QString("/test/value"));
    QCOMPARE( conPath.toLocalPath("/a"), QString("/@host/a"));
    QCOMPARE( conPath.toNormPath("/@host/a"), QString("/a"));
    QCOMPARE( conPath.curHost(), QString("myHost"));
    QCOMPARE( conPath.curPort(), QString("2022"));

    ConnectorPath  noCon( nullptr, "/x");
    QCOMPARE( noCon.localPath(), QString("/x"));
    QVERIFY( noCon.normPath().isEmpty());
    QVERIFY( noCon.toLocalPath("/a").isEmpty());
    QVERIFY( noCon.curHost().isEmpty());
}


void  UtHelper::testSettingsDefault()
{
    UtSettings  store;
    SettingsHandler  set( &store);
    QCOMPARE( set.appSettings(), static_cast<QSettings*>( &store));
    set.readSettings();
    QCOMPARE( set.d.maxRows, 10000);
    QCOMPARE( set.d.encryptPol, int( Arn::EncryptPolicy::PreferNo));
    QCOMPARE( set.d.securityVerMin, 1);
    QCOMPARE( set.d.loginKeyRoundsMin, int( Arn::loginKeyRoundsDefault));
    QVERIFY( set.d.userName.isEmpty());
}


void  UtHelper::testSettingsSaved()
{
    UtSettings  store;
    SettingsHandler  set( &store);
    set.readSettings();
    set.d.userName          = "Some User";
    set.d.contact           = "some contact";
    set.d.location          = "here";
    set.d.font              = "Sans,11";
    set.d.maxRows           = 77;
    set.d.encryptPol        = Arn::EncryptPolicy::MustHave;
    set.d.securityVerMin    = Arn::securityVerMax;
    set.d.loginKeyRoundsMin = 5000;
    set.writeSettings();

    SettingsHandler  set2( &store);
    set2.readSettings();
    QCOMPARE( set2.d.userName, QString("Some User"));
    QCOMPARE( set2.d.contact, QString("some contact"));
    QCOMPARE( set2.d.location, QString("here"));
    QCOMPARE( set2.d.font, QString("Sans,11"));
    QCOMPARE( set2.d.maxRows, 77);
    QCOMPARE( set2.d.encryptPol, int( Arn::EncryptPolicy::MustHave));
    QCOMPARE( set2.d.securityVerMin, int( Arn::securityVerMax));
    QCOMPARE( set2.d.loginKeyRoundsMin, 5000);
}


//// Security values out of range are limited when read
void  UtHelper::testSettingsLimits()
{
    UtSettings  store;
    store.setValue("set/securityVerMin", 1000);
    store.setValue("set/loginKeyRoundsMin", 0);
    SettingsHandler  set( &store);
    set.readSettings();
    QCOMPARE( set.d.securityVerMin, int( Arn::securityVerMax));
    QCOMPARE( set.d.loginKeyRoundsMin, 1);
}


//// Finding wraps around at both ends of the text
void  UtHelper::testTextEditFind()
{
    MTextEdit  edit;
    edit.setPlainText("foo bar foo");
    QTextEdit*  editor = edit.editor();
    auto  pos = [editor]() { return editor->textCursor().selectionStart(); };

    QVERIFY( edit.findFirst("foo"));
    QCOMPARE( edit.selectedText(), QString("foo"));
    QCOMPARE( pos(), 0);
    QVERIFY( edit.findNext());
    QCOMPARE( pos(), 8);
    QVERIFY( edit.findNext());  // Wrap to start
    QCOMPARE( pos(), 0);
    QVERIFY( edit.findPrevious());  // Wrap to end
    QCOMPARE( pos(), 8);
    QVERIFY( edit.findPrevious());
    QCOMPARE( pos(), 0);

    QVERIFY( edit.findNext());
    QVERIFY( edit.findFirst("bar"));  // Before current position
    QCOMPARE( edit.selectedText(), QString("bar"));

    QVERIFY( !edit.findFirst("missing"));
    QVERIFY( !edit.findNext());
    QVERIFY( !edit.findPrevious());
}


void  UtHelper::testTextEditHtml()
{
    MTextEdit  edit;
    edit.setHtml("<b>bold</b> text");
    QCOMPARE( edit.currentIndex(), 1);  // The viewer
    QTextEdit*  view = qobject_cast<QTextEdit*>( edit.currentWidget());
    QVERIFY( view);
    QCOMPARE( view->toPlainText(), QString("bold text"));
    QCOMPARE( edit.text(), QString("<b>bold</b> text"));  // The source

    QVERIFY( edit.findFirst("<b>"));  // Finding is done in the source
    QCOMPARE( edit.currentIndex(), 0);

    edit.setPlainText("plain");
    QCOMPARE( edit.currentIndex(), 0);
    QCOMPARE( edit.text(), QString("plain"));
}


QObject*  newUtHelper()  { return new UtHelper; }

#include "UtHelper.moc"

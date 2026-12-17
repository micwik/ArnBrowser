// Tests of the windows using the persist service of a server: ManageWindow and VcsWindow.
// The test is the service, it checks the requests and sends made up replies.

#include "../common/UtestCommon.hpp"
#include "Connector.hpp"
#include "ManageWindow.hpp"
#include "VcsWindow.hpp"
#include <ArnInc/ArnPersistSapi.hpp>
#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QInputDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QTextEdit>


//// Requests to one function of the service
class UtRequest : public QSignalSpy
{
public:
    UtRequest( ArnPersistSapi* sapi, const char* signal) : QSignalSpy( sapi, signal)  {}

    //! Argument of the latest request, when there is one
    QVariant  arg( int num)  const  { return isEmpty() ? QVariant() : last().value( num); }
};


class UtPersistWin : public QObject
{
    Q_OBJECT
private slots:
    void  init();
    void  cleanup();
    void  testManageItemName();
    void  testManageNewItem();
    void  testManageNewFolder();
    void  testManageNewModes();
    void  testManageItem();
    void  testManageItemValue();
    void  testManageItemModes();
    void  testManagePersist();
    void  testManageReset();
    void  testManageDelete();
    void  testManageSettings();
    void  testVcsWorkTree();
    void  testVcsRefs();
    void  testVcsTags();
    void  testVcsCheckoutDiff();
    void  testVcsCommit();
    void  testVcsTagName();
    void  testVcsMessages();
    void  testEscKey();

private:
    ManageWindow*  newManage( const QString& path);
    VcsWindow*  newVcs();

    Connector*  _con = nullptr;
    UtSettings*  _set = nullptr;
    ArnPersistSapi*  _sapi = nullptr;
    QString  _root;
};


void  UtPersistWin::init()
{
    static int  num = 0;
    _con  = new Connector;
    _set  = new UtSettings;
    _root = QString("/@host/manage%1/").arg( ++num);
    _sapi = new ArnPersistSapi;
    _sapi->open( _con->toLocalPath("//.sys/Persist/Pipes/CommonPipe"), ArnSapi::Mode::Provider);
}


void  UtPersistWin::cleanup()
{
    utCloseWindows();
    delete _sapi;
    delete _set;
    delete _con;
    ArnM::destroyLinkLocal( _root);
}


ManageWindow*  UtPersistWin::newManage( const QString& path)
{
    ManageWindow*  win = new ManageWindow( _set, ConnectorPath( _con, path));
    win->show();
    return win;
}


//// Shown VCS window, all its signals can be connected
VcsWindow*  UtPersistWin::newVcs()
{
    UtMsgCatch  msg;
    VcsWindow*  win = new VcsWindow( _set, _con);
    if (msg.contains("QObject::connect"))
        QTest::qFail("Failed signal connection in VcsWindow", __FILE__, __LINE__);
    win->show();
    return win;
}


//// Which names that can be given for a new item
void  UtPersistWin::testManageItemName()
{
    ManageWindow*  win = newManage( _root);
    QCOMPARE( win->windowTitle(), "Manage " + _con->toNormPath( _root));
    QLineEdit*  itemEdit   = utChild<QLineEdit>( win, "itemEdit");
    QPushButton*  newBut   = utChild<QPushButton>( win, "newButton");
    QPushButton*  saveBut  = utChild<QPushButton>( win, "saveButton");
    QPushButton*  cancelBut = utChild<QPushButton>( win, "cancelButton");
    QVERIFY( !itemEdit->isEnabled());
    QVERIFY( utChild<QCheckBox>( win, "folderButton")->isChecked());
    QVERIFY( newBut->isEnabled());
    QVERIFY( !saveBut->isEnabled());

    QTest::mouseClick( newBut, Qt::LeftButton);
    QVERIFY( itemEdit->isEnabled());
    QVERIFY( !newBut->isEnabled());
    QVERIFY( !saveBut->isEnabled());  // No name yet
    QVERIFY( cancelBut->isEnabled());
    QTest::keyClicks( itemEdit, "/ na me");  // Not allowed characters are skipped
    QCOMPARE( itemEdit->text(), QString("name"));
    QVERIFY( saveBut->isEnabled());

    QTest::mouseClick( cancelBut, Qt::LeftButton);
    QVERIFY( itemEdit->text().isEmpty());
    QVERIFY( !itemEdit->isEnabled());
    QVERIFY( !ArnM::exist( _root + "name"));
}


void  UtPersistWin::testManageNewItem()
{
    ManageWindow*  win = newManage( _root);
    UtRequest  spyRm( _sapi, SIGNAL(pv_rm(QString)));
    UtRequest  spyMandatory( _sapi, SIGNAL(pv_dbMandatory(QString,bool)));
    QTest::mouseClick( utChild<QPushButton>( win, "newButton"), Qt::LeftButton);
    QTest::keyClicks( utChild<QLineEdit>( win, "itemEdit"), "item");
    QTest::mouseClick( utChild<QPushButton>( win, "saveButton"), Qt::LeftButton);
    QVERIFY( ArnM::exist( _root + "item"));
    QTRY_COMPARE( spyRm.arg(0).toString(), _con->toNormPath( _root + "item"));  // No persist file
    QTRY_COMPARE( spyMandatory.arg(1).toBool(), false);
    QVERIFY( utChild<QPushButton>( win, "newButton")->isEnabled());  // Ready for next one
}


//// The folder check box and a trailing "/" in the name follow each other
void  UtPersistWin::testManageNewFolder()
{
    ManageWindow*  win = newManage( _root);
    QLineEdit*  itemEdit = utChild<QLineEdit>( win, "itemEdit");
    QCheckBox*  folder   = utChild<QCheckBox>( win, "folderButton");
    QGroupBox*  types    = utChild<QGroupBox>( win, "typeSelBox");
    QTest::mouseClick( utChild<QPushButton>( win, "newButton"), Qt::LeftButton);
    QTest::keyClicks( itemEdit, "sub");
    QVERIFY( !folder->isChecked());
    QVERIFY( types->isEnabled());

    folder->click();
    QCOMPARE( itemEdit->text(), QString("sub/"));
    QVERIFY( folder->isChecked());
    QVERIFY( !types->isEnabled());  // A folder has no type
    folder->click();
    QCOMPARE( itemEdit->text(), QString("sub"));
    QVERIFY( !folder->isChecked());

    QTest::keyClicks( itemEdit, "/");
    QVERIFY( folder->isChecked());
    QTest::mouseClick( utChild<QPushButton>( win, "saveButton"), Qt::LeftButton);
    QVERIFY( ArnM::exist( _root + "sub/"));
    QVERIFY( Arn::isFolderPath( ArnItem( _root + "sub/").path()));
}


void  UtPersistWin::testManageNewModes()
{
    ManageWindow*  win = newManage( _root);
    UtRequest  spyTouch( _sapi, SIGNAL(pv_touch(QString)));
    auto  addNew = [win]( const QString& name, const char* type, const char* persist) {
        QTest::mouseClick( utChild<QPushButton>( win, "newButton"), Qt::LeftButton);
        QTest::keyClicks( utChild<QLineEdit>( win, "itemEdit"), name);
        utChild<QRadioButton>( win, type)->click();
        utChild<QRadioButton>( win, persist)->click();
        QTest::mouseClick( utChild<QPushButton>( win, "saveButton"), Qt::LeftButton);
    };

    addNew("pipe", "typePipeButton", "persistNoneButton");
    QVERIFY( ArnItem( _root + "pipe").isPipeMode());
    addNew("bidir", "typeBidirButton", "persistDbButton");
    QVERIFY( ArnItem( _root + "bidir").isBiDirMode());
    QVERIFY( ArnItem( _root + "bidir").isSaveMode());
    addNew("file", "typeNormalButton", "persistFileButton");
    QVERIFY( !ArnItem( _root + "file").isSaveMode());
    QTRY_COMPARE( spyTouch.arg(0).toString(), _con->toNormPath( _root + "file"));
}


//// An existing item gets changed type and persistence
void  UtPersistWin::testManageItem()
{
    ArnM::setValue( _root + "item", QString("my value"));
    UtRequest  spyLs( _sapi, SIGNAL(pv_ls(QString)));
    ManageWindow*  win = newManage( _root + "item");
    const QString  normPath = _con->toNormPath( _root + "item");
    QTRY_COMPARE( spyLs.arg(0).toString(), normPath);
    QCOMPARE( utChild<QLineEdit>( win, "pathEdit")->text(), normPath);
    QCOMPARE( utChild<QLineEdit>( win, "itemEdit")->text(), QString("item"));
    QVERIFY( !utChild<QPushButton>( win, "newButton")->isEnabled());  // Only in a folder
    QVERIFY( utChild<QRadioButton>( win, "typeNormalButton")->isChecked());
    QVERIFY( !utChild<QCheckBox>( win, "mandatoryButton")->isEnabled());

    UtRequest  spyMandatory( _sapi, SIGNAL(pv_dbMandatory(QString,bool)));
    utChild<QRadioButton>( win, "typeBidirButton")->click();
    utChild<QRadioButton>( win, "persistDbButton")->click();
    utChild<QCheckBox>( win, "mandatoryButton")->click();
    QTest::mouseClick( utChild<QPushButton>( win, "saveButton"), Qt::LeftButton);
    ArnItem  item( _root + "item");
    QVERIFY( item.isBiDirMode());
    QVERIFY( item.isSaveMode());
    QTRY_COMPARE( spyMandatory.arg(1).toBool(), true);

    QVERIFY( !utChild<QRadioButton>( win, "typeNormalButton")->isEnabled());  // Can't go back
    QVERIFY( !utChild<QRadioButton>( win, "persistNoneButton")->isEnabled());
    QVERIFY( utChild<QPushButton>( win, "resetButton")->isEnabled());
}


//// The value is kept when an item gets persistent, also if the database has an old value
void  UtPersistWin::testManageItemValue()
{
    ArnM::setValue( _root + "item", QString("my value"));
    ManageWindow*  win = newManage( _root + "item");
    utChild<QRadioButton>( win, "persistDbButton")->click();
    QTest::mouseClick( utChild<QPushButton>( win, "saveButton"), Qt::LeftButton);
    ArnM::setValue( _root + "item", QString("from db"));
    QCOMPARE( ArnM::valueString( _root + "item"), QString("from db"));
    QTRY_COMPARE( ArnM::valueString( _root + "item"), QString("my value"));
}


void  UtPersistWin::testManageItemModes()
{
    ArnItem  pipe;
    pipe.addMode( Arn::ObjectMode::Pipe);
    pipe.open( _root + "pipe");
    ManageWindow*  win = newManage( _root + "pipe");
    QVERIFY( utChild<QRadioButton>( win, "typePipeButton")->isChecked());
    QVERIFY( !utChild<QRadioButton>( win, "typeBidirButton")->isEnabled());
    QVERIFY( !utChild<QGroupBox>( win, "persistSelBox")->isEnabled());  // A pipe has no value

    ArnItem  bidir;
    bidir.addMode( Arn::ObjectMode::BiDir);
    bidir.open( _root + "bidir");
    win = newManage( _root + "bidir");
    QVERIFY( utChild<QRadioButton>( win, "typeBidirButton")->isChecked());
    QVERIFY( !utChild<QRadioButton>( win, "typeNormalButton")->isEnabled());
}


//// The replies from the server select the type of persistence
void  UtPersistWin::testManagePersist()
{
    ArnM::setValue( _root + "item", 1);
    const QString  normPath = _con->toNormPath( _root + "item");
    UtRequest  spyMandatory( _sapi, SIGNAL(pv_dbMandatoryLs(QString)));
    ManageWindow*  win = newManage( _root + "item");
    QTRY_COMPARE( spyMandatory.arg(0).toString(), normPath);

    emit _sapi->rq_lsR( QStringList({"/other", normPath}));
    QTRY_VERIFY( utChild<QRadioButton>( win, "persistFileButton")->isChecked());
    QVERIFY( !utChild<QRadioButton>( win, "typePipeButton")->isEnabled());

    emit _sapi->rq_lsR( QStringList("/other"));
    QTRY_VERIFY( utChild<QRadioButton>( win, "persistNoneButton")->isChecked());

    ArnItem( _root + "item").addMode( Arn::ObjectMode::Save);
    emit _sapi->rq_dbMandatoryLsR( QStringList( normPath));
    QTRY_VERIFY( utChild<QRadioButton>( win, "persistDbButton")->isChecked());
    QVERIFY( utChild<QCheckBox>( win, "mandatoryButton")->isChecked());
    emit _sapi->rq_dbMandatoryLsR( QStringList());
    QTRY_VERIFY( !utChild<QCheckBox>( win, "mandatoryButton")->isChecked());
}


//// Reset makes the item again without its modes, the value is kept
void  UtPersistWin::testManageReset()
{
    ArnM::setValue( _root + "item", QString("my value"));
    ArnItem( _root + "item").addMode( Arn::ObjectMode::Save);
    ManageWindow*  win = newManage( _root + "item");
    QPushButton*  reset = utChild<QPushButton>( win, "resetButton");
    QVERIFY( reset->isEnabled());
    UtRequest  spyMandatory( _sapi, SIGNAL(pv_dbMandatory(QString,bool)));
    QTest::mouseClick( reset, Qt::LeftButton);
    QTRY_COMPARE( spyMandatory.count(), 1);
    QCOMPARE( spyMandatory.arg(1).toBool(), false);
    QTRY_COMPARE( ArnM::valueString( _root + "item"), QString("my value"));
    QVERIFY( !ArnItem( _root + "item").isSaveMode());
    QTRY_VERIFY( !reset->isEnabled());
    QCOMPARE( utChild<QLineEdit>( win, "itemEdit")->text(), QString("item"));
}


//// Delete has to be armed first
void  UtPersistWin::testManageDelete()
{
    ArnM::setValue( _root + "item", QString("my value"));
    ManageWindow*  win = newManage( _root + "item");
    QPushButton*  deleteBut = utChild<QPushButton>( win, "deleteButton");
    QVERIFY( !deleteBut->isEnabled());
    utChild<QCheckBox>( win, "armDelButton")->click();
    QVERIFY( deleteBut->isEnabled());

    UtRequest  spyRm( _sapi, SIGNAL(pv_rm(QString)));
    QTest::mouseClick( deleteBut, Qt::LeftButton);
    QTRY_COMPARE( spyRm.arg(0).toString(), _con->toNormPath( _root + "item"));
    QTRY_VERIFY( !ArnM::exist( _root + "item"));
    QTRY_VERIFY( utChild<QLineEdit>( win, "pathEdit")->text().isEmpty());
    QVERIFY( !deleteBut->isEnabled());
    QVERIFY( !utChild<QPushButton>( win, "saveButton")->isEnabled());

    //// A folder is also removed as mandatory in the database
    ArnM::setValue( _root + "sub/leaf", 1);
    UtRequest  spyMandatory( _sapi, SIGNAL(pv_dbMandatory(QString,bool)));
    win = newManage( _root + "sub/");
    utChild<QCheckBox>( win, "armDelButton")->click();
    QTest::mouseClick( utChild<QPushButton>( win, "deleteButton"), Qt::LeftButton);
    QTRY_COMPARE( spyMandatory.arg(0).toString(), _con->toNormPath( _root + "sub/"));
    QTRY_VERIFY( !ArnM::exist( _root + "sub/leaf"));
}


void  UtPersistWin::testManageSettings()
{
    QPointer<ManageWindow>  win = newManage( _root);
    win->move( 31, 42);
    win->resize( 510, 420);
    win->close();
    QTRY_VERIFY( !win);
    win = newManage( _root);
    QCOMPARE( win->pos(), QPoint( 31, 42));
    QCOMPARE( win->size(), QSize( 510, 420));

    QPointer<VcsWindow>  vcs = newVcs();
    vcs->move( 31, 42);
    vcs->close();
    QTRY_VERIFY( !vcs);
    vcs = newVcs();
    QCOMPARE( vcs->pos(), QPoint( 31, 42));
}


void  UtPersistWin::testVcsWorkTree()
{
    VcsWindow*  win = newVcs();
    QListWidget*  files  = utChild<QListWidget>( win, "filesView");
    QTextEdit*  text     = utChild<QTextEdit>( win, "textView");
    QPushButton*  status = utChild<QPushButton>( win, "statusButton");
    utChild<QRadioButton>( win, "treeWorkButton")->click();
    QVERIFY( utChild<QPushButton>( win, "commitButton")->isEnabled());
    QVERIFY( !utChild<QPushButton>( win, "checkoutButton")->isEnabled());
    QVERIFY( !utChild<QPushButton>( win, "diffButton")->isEnabled());

    UtRequest  spyLs( _sapi, SIGNAL(pv_ls(QString)));
    QTest::mouseClick( utChild<QPushButton>( win, "reLoadButton"), Qt::LeftButton);
    QTRY_COMPARE( spyLs.count(), 1);
    emit _sapi->rq_lsR( QStringList({"a", "b"}));
    QTRY_COMPARE( files->count(), 2);
    QCOMPARE( files->item(1)->text(), QString("b"));

    UtRequest  spyStatus( _sapi, SIGNAL(pv_vcsStatus()));
    QTest::mouseClick( status, Qt::LeftButton);
    QTRY_COMPARE( spyStatus.count(), 1);
    emit _sapi->rq_vcsStatusR("on branch");
    QTRY_VERIFY( text->toPlainText().contains("on branch"));
}


//// Selecting a ref asks for its log
void  UtPersistWin::testVcsRefs()
{
    VcsWindow*  win = newVcs();
    QComboBox*  refSel = utChild<QComboBox>( win, "refSel");
    QTextEdit*  text   = utChild<QTextEdit>( win, "textView");
    UtRequest  spyLog( _sapi, SIGNAL(pv_vcsLog(int)));
    UtRequest  spyRecord( _sapi, SIGNAL(pv_vcsLogRecord(QString)));
    utChild<QRadioButton>( win, "treeRepoButton")->click();
    utChild<QRadioButton>( win, "refIdButton")->click();
    QTRY_COMPARE( spyLog.arg(0).toInt(), 100);

    emit _sapi->rq_vcsLogR( QStringList({"id1", "id2"}), QStringList({"message one", "message two"}));
    QTRY_COMPARE( refSel->count(), 2);
    QCOMPARE( refSel->itemText(1), QString("message two"));
    QTRY_COMPARE( spyRecord.arg(0).toString(), QString("id1"));  // First one is selected

    refSel->setCurrentIndex( 1);
    QTRY_COMPARE( spyRecord.arg(0).toString(), QString("id2"));
    QCOMPARE( spyRecord.count(), 2);
    emit _sapi->rq_vcsLogRecordR("log of two");
    QTRY_VERIFY( text->toPlainText().contains("log of two"));

    UtRequest  spyFiles( _sapi, SIGNAL(pv_vcsFiles(QString)));
    QTest::mouseClick( utChild<QPushButton>( win, "reLoadButton"), Qt::LeftButton);
    QTRY_COMPARE( spyFiles.arg(0).toString(), QString("id2"));
    emit _sapi->rq_vcsFilesR( QStringList({"f1", "f2", "f3"}));
    QTRY_COMPARE( utChild<QListWidget>( win, "filesView")->count(), 3);

    utChild<QRadioButton>( win, "treeWorkButton")->click();
    QCOMPARE( utChild<QListWidget>( win, "filesView")->count(), 0);
}


void  UtPersistWin::testVcsTags()
{
    VcsWindow*  win = newVcs();
    QComboBox*  refSel = utChild<QComboBox>( win, "refSel");
    UtRequest  spyTags( _sapi, SIGNAL(pv_vcsTags()));
    UtRequest  spyRecord( _sapi, SIGNAL(pv_vcsLogRecord(QString)));
    utChild<QRadioButton>( win, "treeRepoButton")->click();
    utChild<QRadioButton>( win, "refTagButton")->click();
    QTRY_COMPARE( spyTags.count(), 1);
    emit _sapi->rq_vcsTagsR( QStringList({"v1", "v2"}));
    QTRY_COMPARE( refSel->count(), 2);
    refSel->setCurrentIndex( 1);
    QTRY_COMPARE( spyRecord.arg(0).toString(), QString("v2"));
}


//// Checkout and diff are for the selected ref and files
void  UtPersistWin::testVcsCheckoutDiff()
{
    VcsWindow*  win = newVcs();
    QListWidget*  files = utChild<QListWidget>( win, "filesView");
    utChild<QRadioButton>( win, "treeRepoButton")->click();
    utChild<QRadioButton>( win, "refTagButton")->click();
    emit _sapi->rq_vcsTagsR( QStringList("v1"));
    emit _sapi->rq_vcsFilesR( QStringList({"f1", "f2"}));
    QTRY_COMPARE( files->count(), 2);
    QTRY_COMPARE( utChild<QComboBox>( win, "refSel")->count(), 1);
    files->item(1)->setSelected( true);

    UtRequest  spyDiff( _sapi, SIGNAL(pv_vcsDiff(QString,QStringList)));
    QTest::mouseClick( utChild<QPushButton>( win, "diffButton"), Qt::LeftButton);
    QTRY_COMPARE( spyDiff.arg(0).toString(), QString("v1"));
    QCOMPARE( spyDiff.arg(1).toStringList(), QStringList("f2"));
    emit _sapi->rq_vcsDiffR("the diff");
    QTRY_VERIFY( utChild<QTextEdit>( win, "textView")->toPlainText().contains("the diff"));

    UtRequest  spyCheckout( _sapi, SIGNAL(pv_vcsCheckout(QString,QStringList)));
    QTest::mouseClick( utChild<QPushButton>( win, "checkoutButton"), Qt::LeftButton);
    QTRY_COMPARE( spyCheckout.arg(0).toString(), QString("v1"));
    QCOMPARE( spyCheckout.arg(1).toStringList(), QStringList("f2"));
}


void  UtPersistWin::testVcsCommit()
{
    VcsWindow*  win = newVcs();
    UtRequest  spyCommit( _sapi, SIGNAL(pv_vcsCommit(QString,QStringList,QString,QString)));
    QPushButton*  commitBut = utChild<QPushButton>( win, "commitButton");
    utChild<QRadioButton>( win, "treeWorkButton")->click();
    for (const char* message : {"", "my message"}) {
        QTest::mouseClick( commitBut, Qt::LeftButton);
        QInputDialog*  dialog = win->findChildren<QInputDialog*>().value(0);
        QVERIFY( dialog);
        dialog->setTextValue( message);
        dialog->accept();
        delete dialog;
    }
    QTRY_COMPARE( spyCommit.arg(0).toString(), QString("my message"));
    QCOMPARE( spyCommit.count(), 1);  // Not with an empty message
}


void  UtPersistWin::testVcsTagName()
{
    VcsWindow*  win = newVcs();
    QTextEdit*  text = utChild<QTextEdit>( win, "textView");
    UtRequest  spyTag( _sapi, SIGNAL(pv_vcsTag(QString,QString)));
    auto  setTag = [win]( const QString& name) {
        QTest::mouseClick( utChild<QPushButton>( win, "tagButton"), Qt::LeftButton);
        QInputDialog*  dialog = win->findChildren<QInputDialog*>().value(0);
        if (!dialog)  return;
        dialog->setTextValue( name);
        dialog->accept();
        delete dialog;
    };

    setTag("");
    QVERIFY( text->toPlainText().isEmpty());
    for (const char* name : {"a b", "a/b", "a\\b"}) {
        text->clear();
        setTag( name);
        QVERIFY( text->toPlainText().contains("Invalid tagname"));
    }
    setTag("v1.0");
    QTRY_COMPARE( spyTag.arg(0).toString(), QString("v1.0"));
    QCOMPARE( spyTag.count(), 1);
}


//// Replies only shown as text, or not used
void  UtPersistWin::testVcsMessages()
{
    VcsWindow*  win = newVcs();
    QTextEdit*  text = utChild<QTextEdit>( win, "textView");
    emit _sapi->rq_vcsProgress( 10, "progress");
    emit _sapi->rq_vcsUserSettingsR("name", "mail");
    emit _sapi->rq_vcsTagR();
    emit _sapi->rq_vcsCommitR();
    emit _sapi->rq_vcsCheckoutR();
    emit _sapi->rq_vcsBranchesR( QStringList("branch"));
    emit _sapi->rq_vcsNotify("notify text");
    QTRY_COMPARE( text->toPlainText().trimmed(), QString("notify text"));
}


//// The Esc key closes the window in the same way as its window button
void  UtPersistWin::testEscKey()
{
    auto  test = [this]( QWidget* window, const QString& settingsName) {
        QPointer<QWidget>  win = window;
        win->move( 31, 42);
        QTest::keyClick( win, Qt::Key_Escape);
        QTest::qWait( 1);
        QVERIFY2( !win, qPrintable( settingsName));
        QCOMPARE( _set->value( settingsName + "/pos").toPoint(), QPoint( 31, 42));
    };
    test( newManage( _root), "manage");
    test( newVcs(), "vcs");
}


QObject*  newUtPersistWin()  { return new UtPersistWin; }

#include "UtPersistWin.moc"

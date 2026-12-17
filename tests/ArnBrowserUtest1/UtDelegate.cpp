// Tests of the cell editors: MultiDelegate in a table view

#include "../common/UtestCommon.hpp"
#include "MultiDelegate.hpp"
#include "ItemDataRole.hpp"
#include <QTableView>
#include <QHeaderView>
#include <QStandardItemModel>
#include <QTimeEdit>
#include <QDateEdit>
#include <QCalendarWidget>
#include <QComboBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QListWidget>
#include <QScrollArea>
#include <QLabel>
#include <QIcon>


class UtDelegate : public QObject
{
    Q_OBJECT
private slots:
    void  init();
    void  cleanup();
    void  testEditTime();
    void  testEditDate();
    void  testEditDateTime();
    void  testEditText();
    void  testEditBool();
    void  testEditEnum();
    void  testEditBitSet();
    void  testEditBitSetLong();
    void  testEditSubEnum();
    void  testEditSubEnumOnly();
    void  testStringListNoEditor();
    void  testFirstColumn();
    void  testViewPicture_data();
    void  testViewPicture();
    void  testPaintPicture();
    void  testSizeHint();
    void  testPlainEditors();

private:
    QModelIndex  setCell( const QVariant& value);
    template <class T> T*  edit( const QModelIndex& index);
    void  commit( QWidget* editor);

    QStandardItemModel*  _model = nullptr;
    QTableView*  _view = nullptr;
    MultiDelegate*  _delegate = nullptr;
};


void  UtDelegate::init()
{
    _model    = new QStandardItemModel( 2, 2);
    _view     = new QTableView;
    _delegate = new MultiDelegate( _view);
    _view->setModel( _model);
    _view->setItemDelegate( _delegate);
    _view->resize( 600, 400);
    _view->setColumnWidth( 1, 300);
    _view->show();
    QVERIFY( QTest::qWaitForWindowExposed( _view));
}


void  UtDelegate::cleanup()
{
    delete _view;
    delete _model;
}


//// Value in the second column, the first one has no inline editor
QModelIndex  UtDelegate::setCell( const QVariant& value)
{
    QModelIndex  index = _model->index( 0, 1);
    _model->setData( index, value, Qt::EditRole);
    return index;
}


//// Start editing, returns the editor if it is of the expected class
template <class T>
T*  UtDelegate::edit( const QModelIndex& index)
{
    _view->setCurrentIndex( index);
    _view->edit( index);
    return qobject_cast<T*>( _view->indexWidget( index));
}


//// End editing with the Enter key
void  UtDelegate::commit( QWidget* editor)
{
    QPointer<QWidget>  ed = editor;
    QTest::keyClick( editor, Qt::Key_Return);
    QTRY_VERIFY( !ed);
}


void  UtDelegate::testEditTime()
{
    QModelIndex  index = setCell( QTime( 12, 34));
    QTimeEdit*  editor = edit<QTimeEdit>( index);
    QVERIFY( editor);
    QCOMPARE( editor->time(), QTime( 12, 34));
    editor->setTime( QTime( 1, 2));
    commit( editor);
    QCOMPARE( index.data( Qt::EditRole).toTime(), QTime( 1, 2));
}


void  UtDelegate::testEditDate()
{
    QModelIndex  index = setCell( QDate( 2026, 1, 2));
    QDateEdit*  editor = edit<QDateEdit>( index);
    QVERIFY( editor);
    QCOMPARE( editor->date(), QDate( 2026, 1, 2));
    QVERIFY( editor->calendarPopup());
    QCOMPARE( editor->calendarWidget()->firstDayOfWeek(), Qt::Monday);
    editor->setDate( QDate( 2027, 3, 4));
    commit( editor);
    QCOMPARE( index.data( Qt::EditRole).toDate(), QDate( 2027, 3, 4));
}


void  UtDelegate::testEditDateTime()
{
    const QDateTime  before( QDate( 2026, 1, 2), QTime( 3, 4));
    const QDateTime  after( QDate( 2027, 5, 6), QTime( 7, 8));
    QModelIndex  index = setCell( before);
    QDateTimeEdit*  editor = edit<QDateTimeEdit>( index);
    QVERIFY( editor);
    QCOMPARE( editor->dateTime(), before);
    editor->setDateTime( after);
    commit( editor);
    QCOMPARE( index.data( Qt::EditRole).toDateTime(), after);
}


void  UtDelegate::testEditText()
{
    QModelIndex  index = setCell( QString("before"));
    QLineEdit*  editor = edit<QLineEdit>( index);
    QVERIFY( editor);
    QCOMPARE( editor->text(), QString("before"));

    _model->setData( index, QString("other"));  // A changed value doesn't disturb the editing
    QCOMPARE( editor->text(), QString("before"));

    editor->setText("after");
    commit( editor);
    QCOMPARE( index.data( Qt::EditRole).toString(), QString("after"));
}


void  UtDelegate::testEditBool()
{
    QModelIndex  index = setCell( false);
    QComboBox*  editor = edit<QComboBox>( index);
    QVERIFY( editor);
    QCOMPARE( editor->currentIndex(), 0);
    editor->setCurrentIndex( 1);
    commit( editor);
    QCOMPARE( index.data( Qt::EditRole).toBool(), true);
}


void  UtDelegate::testEditEnum()
{
    QModelIndex  index = setCell( QString("Two"));
    _model->setData( index, QStringList({"One", "Two", "Three"}), ItemDataRole::EnumList);
    QComboBox*  editor = edit<QComboBox>( index);
    QVERIFY( editor);
    QCOMPARE( editor->count(), 3);
    QCOMPARE( editor->currentText(), QString("Two"));
    editor->setCurrentIndex( 2);
    commit( editor);
    QCOMPARE( index.data( Qt::EditRole).toString(), QString("Three"));
}


void  UtDelegate::testEditBitSet()
{
    QModelIndex  index = setCell( QStringList({"Read"}));
    _model->setData( index, QStringList({"Read", "Write", "Create"}), ItemDataRole::EnumList);
    QScrollArea*  editor = edit<QScrollArea>( index);
    QVERIFY( editor);
    QListWidget*  bits = editor->findChild<QListWidget*>("Bits");
    QVERIFY( bits);
    QCOMPARE( bits->count(), 3);
    QCOMPARE( bits->item(0)->checkState(), Qt::Checked);
    QCOMPARE( bits->item(1)->checkState(), Qt::Unchecked);

    bits->item(0)->setCheckState( Qt::Unchecked);
    bits->item(1)->setCheckState( Qt::Checked);
    bits->item(2)->setCheckState( Qt::Checked);
    commit( editor);
    QCOMPARE( index.data( Qt::EditRole).toStringList(), QStringList({"Write", "Create"}));
}


//// An editor with many bits is limited in height and has a scroll bar
void  UtDelegate::testEditBitSetLong()
{
    QStringList  names;
    for (int i = 0; i < 30; ++i)
        names += QString("Bit%1").arg( i);
    QModelIndex  index = setCell( QStringList());
    _model->setData( index, names, ItemDataRole::EnumList);
    QScrollArea*  editor = edit<QScrollArea>( index);
    QVERIFY( editor);
    QListWidget*  bits = editor->findChild<QListWidget*>("Bits");
    QVERIFY( bits);
    QCOMPARE( bits->count(), 30);
    QVERIFY( editor->maximumHeight() < bits->maximumHeight());
}


void  UtDelegate::testEditSubEnum()
{
    QModelIndex  index = setCell( QStringList({"Read", "Mid", "B"}));
    _model->setData( index, QStringList({"Read", "Write"}), ItemDataRole::EnumList);
    _model->setData( index, QStringList({"Level", "Kind"}), ItemDataRole::SubEnumNameList);
    _model->setData( index, QStringList({":0:Low", ":0:Mid", ":0:High", ":1:A", ":1:B"}), ItemDataRole::SubEnumList);
    QScrollArea*  editor = edit<QScrollArea>( index);
    QVERIFY( editor);
    QListWidget*  bits = editor->findChild<QListWidget*>("Bits");
    QComboBox*  level  = editor->findChild<QComboBox*>("SubEnum:0");
    QComboBox*  kind   = editor->findChild<QComboBox*>("SubEnum:1");
    QVERIFY( bits && level && kind);
    QCOMPARE( level->count(), 3);
    QCOMPARE( level->currentText(), QString("Mid"));
    QCOMPARE( kind->currentText(), QString("B"));

    bits->item(0)->setCheckState( Qt::Unchecked);
    level->setCurrentIndex( 2);
    commit( editor);
    QCOMPARE( index.data( Qt::EditRole).toStringList(), QStringList({"High", "B"}));
}


void  UtDelegate::testEditSubEnumOnly()
{
    QModelIndex  index = setCell( QStringList({"Low"}));
    _model->setData( index, QStringList(), ItemDataRole::EnumList);
    _model->setData( index, QStringList({"Level"}), ItemDataRole::SubEnumNameList);
    _model->setData( index, QStringList({":0:Low", ":0:High"}), ItemDataRole::SubEnumList);
    QScrollArea*  editor = edit<QScrollArea>( index);
    QVERIFY( editor);
    QVERIFY( !editor->findChild<QListWidget*>("Bits"));
    QComboBox*  level = editor->findChild<QComboBox*>("SubEnum:0");
    QVERIFY( level);
    level->setCurrentIndex( 1);
    commit( editor);
    QCOMPARE( index.data( Qt::EditRole).toStringList(), QStringList({"High"}));
}


//// A string list that isn't a bit set has no special editor
void  UtDelegate::testStringListNoEditor()
{
    QModelIndex  index = setCell( QStringList({"a", "b"}));
    QVERIFY( !edit<QScrollArea>( index));
}


//// The first column has no inline editor, the request is sent on
void  UtDelegate::testFirstColumn()
{
    QModelIndex  index = _model->index( 0, 0);
    _model->setData( index, QString("name"));
    QSignalSpy  spyEdit( _delegate, SIGNAL(itemEditTrigged(QModelIndex)));
    QVERIFY( !edit<QWidget>( index));
    QCOMPARE( spyEdit.count(), 1);
    QCOMPARE( spyEdit.at(0).at(0).toModelIndex(), index);
}


void  UtDelegate::testViewPicture_data()
{
    QTest::addColumn<QVariant>("value");
    QPixmap  pixmap( 20, 10);
    pixmap.fill( Qt::red);
    QTest::newRow("image")  << QVariant( pixmap.toImage());
    QTest::newRow("pixmap") << QVariant( pixmap);
    QTest::newRow("icon")   << QVariant( QIcon( pixmap));
}


//// Editing a picture shows it in a window, closing the window leaves the picture as it was
void  UtDelegate::testViewPicture()
{
    QFETCH( QVariant, value);
    QModelIndex  index = setCell( value);
    PixmapViewer*  viewer = edit<PixmapViewer>( index);
    QVERIFY( viewer);
    QVERIFY( viewer->isVisible());
    QLabel*  label = viewer->findChild<QLabel*>();
    QVERIFY( label);
    QVERIFY( label->grab().toImage().pixelColor( 5, 5) == QColor( Qt::red));

    QPointer<PixmapViewer>  ptr = viewer;
    QSignalSpy  spyClose( _delegate, SIGNAL(closeEditor(QWidget*,QAbstractItemDelegate::EndEditHint)));
    viewer->reject();
    QTRY_VERIFY( !ptr);
    QVERIFY( spyClose.count() >= 1);
    QEXPECT_FAIL("", "Known bug: the picture is lost when the viewer is closed, "
                     "setModelData() doesn't know the class name PixmapViewer", Continue);
    QCOMPARE( index.data( Qt::EditRole).userType(), value.userType());
}


void  UtDelegate::testPaintPicture()
{
    QPixmap  pixmap( 20, 10);
    pixmap.fill( Qt::red);
    const QVariantList  values = { pixmap.toImage(), pixmap, QIcon( pixmap)};
    for (const QVariant& value : values) {
        QModelIndex  index = setCell( value);
        _view->clearSelection();
        _view->setCurrentIndex( _model->index( 1, 0));
        QPoint  pos = _view->visualRect( index).topLeft() + QPoint( 5, 5);
        QCOMPARE( _view->viewport()->grab().toImage().pixelColor( pos), QColor( Qt::red));

        //// A frame around when selected
        _view->setCurrentIndex( index);
        QImage  img = _view->viewport()->grab().toImage();
        QCOMPARE( img.pixelColor( _view->visualRect( index).topLeft()), QColor( 0, 0, 255));
    }
}


void  UtDelegate::testSizeHint()
{
    QStyleOptionViewItem  option;
    QPixmap  pixmap( 200, 100);
    const QVariantList  values = { pixmap.toImage(), pixmap, QIcon( pixmap)};
    for (const QVariant& value : values)
        QCOMPARE( _delegate->sizeHint( option, setCell( value)), QSize( 45, 30));
    QVERIFY( _delegate->sizeHint( option, setCell( QString("text"))) != QSize( 45, 30));
}


//// Check box and list widget as editor, not created by the delegate itself
void  UtDelegate::testPlainEditors()
{
    QModelIndex  index = setCell( true);
    QCheckBox  box;
    _delegate->setEditorData( &box, index);
    QVERIFY( box.isChecked());
    box.setChecked( false);
    _delegate->setModelData( &box, _model, index);
    QCOMPARE( index.data( Qt::EditRole).toBool(), false);

    QListWidget  list;
    for (const char* text : {"a", "b", "c"}) {
        QListWidgetItem*  item = new QListWidgetItem( text, &list);
        item->setCheckState( *text == 'b' ? Qt::Unchecked : Qt::Checked);
    }
    _delegate->setEditorData( &list, index);
    _delegate->setModelData( &list, _model, index);
    QCOMPARE( index.data( Qt::EditRole).toStringList(), QStringList({"a", "c"}));
}


QObject*  newUtDelegate()  { return new UtDelegate; }

#include "UtDelegate.moc"

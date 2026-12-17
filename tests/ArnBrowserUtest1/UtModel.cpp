// Tests of the tree model: ArnModel and ArnNode, with local Arn data.
// The monitor needs a server to find the children, so here they are reported by the test.

#include "../common/UtestCommon.hpp"
#include "ArnModel.hpp"
#include "Connector.hpp"
#include "ItemDataRole.hpp"
#include <ArnInc/ArnClient.hpp>
#include <QBrush>
#include <QPixmap>


class UtModel : public QObject
{
    Q_OBJECT
private slots:
    void  init();
    void  cleanup();
    void  testTree();
    void  testHeaderAndFlags();
    void  testValueTypes();
    void  testSetData();
    void  testFolderValue();
    void  testFolderName();
    void  testInfoTooltip();
    void  testSet();
    void  testBitSet();
    void  testBitSetSubEnum();
    void  testProperty();
    void  testDecoration();
    void  testHidden();
    void  testItemChange();
    void  testItemDestroyed();
    void  testFakePath();
    void  testClear();

private:
    QModelIndex  child( const QModelIndex& parent, const QString& path)  const;
    QModelIndex  add( const QModelIndex& parent, const QString& path);
    QModelIndex  addFolder( const QString& name);
    QVariant  value( const QModelIndex& index, int role = Qt::DisplayRole)  const;

    Connector*  _connector = nullptr;
    ArnClient*  _client = nullptr;
    ArnModel*  _model = nullptr;
    QString  _root;  // Own data path for each test function
    QModelIndex  _rootIndex;
};


void  UtModel::init()
{
    static int  num = 0;
    QString  rootName = QString("ut%1/").arg( ++num);
    _root      = "/@host/" + rootName;
    _connector = new Connector;
    _client    = new ArnClient;
    _model     = new ArnModel( _connector);
    _model->setClient( _client);
    _model->start();
    _model->fetchMore( QModelIndex());
    _rootIndex = add( QModelIndex(), _root);
    QVERIFY( _rootIndex.isValid());
    _model->fetchMore( _rootIndex);
}


void  UtModel::cleanup()
{
    delete _model;
    delete _client;
    delete _connector;
    ArnM::destroyLinkLocal( _root);
}


//// Child with the given full path
QModelIndex  UtModel::child( const QModelIndex& parent, const QString& path)  const
{
    for (int i = 0; i < _model->rowCount( parent); ++i) {
        QModelIndex  index = _model->index( i, 0, parent);
        if (_model->data( index, ArnModel::Role::Path).toString() == path)
            return index;
    }
    return QModelIndex();
}


//// Report a found child, as the monitor does
QModelIndex  UtModel::add( const QModelIndex& parent, const QString& path)
{
    _model->netChildFound( path, _model->nodeFromIndex( parent));
    return child( parent, path);
}


//// Not expanded folder
QModelIndex  UtModel::addFolder( const QString& name)
{
    return add( _rootIndex, _root + name);
}


//// The value column of a node
QVariant  UtModel::value( const QModelIndex& index, int role)  const
{
    return _model->data( _model->index( index.row(), 1, index.parent()), role);
}


//// Nodes are sorted, unique and have the right parents
void  UtModel::testTree()
{
    QSignalSpy  spyInserted( _model, SIGNAL(rowInserted(QModelIndex,int)));
    add( _rootIndex, _root + "b");
    add( _rootIndex, _root + "c/");
    add( _rootIndex, _root + "a");
    add( _rootIndex, _root + "b");  // Already there
    QCOMPARE( spyInserted.count(), 3);
    QCOMPARE( _model->rowCount( _rootIndex), 3);
    QCOMPARE( _model->columnCount( _rootIndex), 2);
    QStringList  names;
    for (int i = 0; i < 3; ++i)
        names += _model->data( _model->index( i, 0, _rootIndex), Qt::DisplayRole).toString();
    QCOMPARE( names, QStringList({"a", "b", "c"}));

    QModelIndex  folder = child( _rootIndex, _root + "c/");
    QVERIFY( _model->hasChildren( folder));
    QVERIFY( _model->canFetchMore( folder));
    _model->fetchMore( folder);
    QVERIFY( !_model->canFetchMore( folder));
    QModelIndex  leaf = add( folder, _root + "c/x");
    QVERIFY( leaf.isValid());
    QCOMPARE( _model->parent( leaf), folder);
    QCOMPARE( _model->parent( folder), _rootIndex);
    QCOMPARE( _model->parent( _rootIndex), QModelIndex());
    QVERIFY( !_model->hasChildren( leaf));
    QVERIFY( !_model->canFetchMore( leaf));
    QCOMPARE( _model->rowCount( _model->index( folder.row(), 1, _rootIndex)), 0);  // Only column 0

    QVERIFY( !_model->index( -1, 0, _rootIndex).isValid());
    QVERIFY( !_model->index( 99, 0, _rootIndex).isValid());
    QVERIFY( !_model->indexFromNode( nullptr, 0).isValid());
    QCOMPARE( _model->indexFromNode( _model->nodeFromIndex( leaf), 0), leaf);
}


void  UtModel::testHeaderAndFlags()
{
    QCOMPARE( _model->headerData( 0, Qt::Horizontal, Qt::DisplayRole).toString(), QString("Path"));
    QCOMPARE( _model->headerData( 1, Qt::Horizontal, Qt::DisplayRole).toString(), QString("Value"));
    QVERIFY( !_model->headerData( 2, Qt::Horizontal, Qt::DisplayRole).isValid());
    QVERIFY( !_model->headerData( 0, Qt::Vertical, Qt::DisplayRole).isValid());

    auto  isEditable = [this]( const QModelIndex& index, int column) {
        return bool( _model->flags( _model->index( index.row(), column, index.parent())) & Qt::ItemIsEditable);
    };
    QModelIndex  folder = addFolder("folder/");
    QModelIndex  leaf   = add( _rootIndex, _root + "leaf");
    QVERIFY( isEditable( leaf, 0));  // Opens an editor window
    QVERIFY( isEditable( leaf, 1));
    QVERIFY( !isEditable( folder, 0));
    QVERIFY( !isEditable( folder, 1));
    add( folder, _root + "folder/value");
    QVERIFY( isEditable( folder, 1));
    QCOMPARE( _model->flags( QModelIndex()), Qt::ItemFlags( Qt::ItemIsEnabled));
}


void  UtModel::testValueTypes()
{
    const QDate  date( 2026, 2, 3);
    ArnM::setValue( _root + "str", QString("text"));
    ArnM::setValue( _root + "bytes", QByteArray("bytes"));
    ArnM::setValue( _root + "lines", QString("first\nsecond"));
    ArnM::setValue( _root + "int", 12);
    ArnM::setValue( _root + "date", QVariant( date));

    QCOMPARE( value( add( _rootIndex, _root + "str")).toString(), QString("text"));
    QCOMPARE( value( add( _rootIndex, _root + "bytes")).toString(), QString("bytes"));
    QCOMPARE( value( add( _rootIndex, _root + "lines")).toString(), QString("first"));  // Only first line
    QCOMPARE( value( add( _rootIndex, _root + "int")).toInt(), 12);
    QVariant  dateValue = value( add( _rootIndex, _root + "date"));
    QCOMPARE( dateValue.userType(), int( QMetaType::QDate));
    QCOMPARE( dateValue.toDate(), date);
}


void  UtModel::testSetData()
{
    ArnM::setValue( _root + "v", QString("old"));
    QModelIndex  leaf     = add( _rootIndex, _root + "v");
    QModelIndex  valIndex = _model->index( leaf.row(), 1, _rootIndex);
    QSignalSpy  spyChanged( _model, SIGNAL(dataChanged(QModelIndex,QModelIndex)));

    QVERIFY( _model->setData( valIndex, QString("new")));
    QCOMPARE( ArnM::valueString( _root + "v"), QString("new"));
    QVERIFY( spyChanged.count() >= 1);

    QVERIFY( _model->setData( valIndex, 34));
    QCOMPARE( ArnM::valueInt( _root + "v"), 34);
    QVERIFY( _model->setData( valIndex, QByteArray("bytes")));
    QCOMPARE( ArnM::valueByteArray( _root + "v"), QByteArray("bytes"));
    QVERIFY( _model->setData( valIndex, QDate( 2026, 2, 3)));
    QCOMPARE( ArnM::valueVariant( _root + "v").toDate(), QDate( 2026, 2, 3));

    QVERIFY( !_model->setData( QModelIndex(), 1));
    QVERIFY( !_model->setData( valIndex, 1, Qt::DisplayRole));
}


//// A folder shows and edits its child "value", also when not expanded
void  UtModel::testFolderValue()
{
    ArnM::setValue( _root + "f/value", QString("val"));
    QModelIndex  folder = addFolder("f/");
    QVERIFY( value( folder).toString().isEmpty());
    add( folder, _root + "f/value");
    QCOMPARE( _model->rowCount( folder), 0);  // Not expanded
    QCOMPARE( value( folder).toString(), QString("val"));

    QVERIFY( _model->setData( _model->index( folder.row(), 1, _rootIndex), QString("edited")));
    QCOMPARE( ArnM::valueString( _root + "f/value"), QString("edited"));

    ArnM::destroyLinkLocal( _root + "f/value");
    QTRY_VERIFY( value( folder).toString().isEmpty());
}


//// A folder without "value" shows its child "name", in another color
void  UtModel::testFolderName()
{
    ArnM::setValue( _root + "f/name", QString("The name"));
    QModelIndex  folder = addFolder("f/");
    QVERIFY( !value( folder, Qt::ForegroundRole).isValid());
    add( folder, _root + "f/name");
    QCOMPARE( value( folder).toString(), QString("The name"));
    QCOMPARE( value( folder, Qt::ForegroundRole).value<QBrush>().color(), QColor( Qt::darkBlue));

    ArnM::setValue( _root + "f/value", 1);
    add( folder, _root + "f/value");
    QCOMPARE( value( folder).toInt(), 1);
    QVERIFY( !value( folder, Qt::ForegroundRole).isValid());

    ArnM::destroyLinkLocal( _root + "f/value");
    QTRY_COMPARE( value( folder).toString(), QString("The name"));
    ArnM::destroyLinkLocal( _root + "f/name");
    QTRY_VERIFY( value( folder).toString().isEmpty());
}


//// The text between <tt> and </tt> in "info" is the tooltip
void  UtModel::testInfoTooltip()
{
    ArnM::setValue( _root + "f/info", QString("before <tt>line1\nline2</tt> after"));
    QModelIndex  folder = addFolder("f/");
    QVERIFY( !_model->data( folder, Qt::ToolTipRole).isValid());
    add( folder, _root + "f/info");
    QCOMPARE( _model->data( folder, Qt::ToolTipRole).toString(), QString("line1\nline2"));

    ArnM::setValue( _root + "f/info", QString("no tooltip"));
    QVERIFY( !_model->data( folder, Qt::ToolTipRole).isValid());

    ArnM::setValue( _root + "f/info", QString("<tt>x</tt>"));
    QCOMPARE( _model->data( folder, Qt::ToolTipRole).toString(), QString("x"));
    ArnM::destroyLinkLocal( _root + "f/info");
    QTRY_VERIFY( !_model->data( folder, Qt::ToolTipRole).isValid());
}


//// "set" gives the possible values as texts
void  UtModel::testSet()
{
    ArnM::setValue( _root + "f/set", QString("0=Off 0x1=On 5=Auto"));
    ArnM::setValue( _root + "f/value", 1);
    QModelIndex  folder = addFolder("f/");
    add( folder, _root + "f/set");
    QVERIFY( !value( folder, ItemDataRole::EnumList).isValid());  // Still no value
    add( folder, _root + "f/value");

    QCOMPARE( value( folder).toString(), QString("< On >"));  // Also found with hex key
    QCOMPARE( value( folder, Qt::EditRole).toString(), QString("On"));
    QCOMPARE( value( folder, ItemDataRole::EnumList).toStringList(), QStringList({"Off", "On", "Auto"}));
    QVERIFY( !_model->data( folder, ItemDataRole::EnumList).isValid());  // Only value column

    QVERIFY( _model->setData( _model->index( folder.row(), 1, _rootIndex), QString("Auto")));
    QCOMPARE( ArnM::valueInt( _root + "f/value"), 5);
    ArnM::setValue( _root + "f/value", 7);
    QCOMPARE( value( folder).toString(), QString("< 7? >"));

    ArnM::setValue( _root + "f/set", QString("7=Seven"));
    QCOMPARE( value( folder).toString(), QString("< Seven >"));

    ArnM::destroyLinkLocal( _root + "f/set");
    QTRY_COMPARE( value( folder).toString(), QString("7"));
    QVERIFY( !value( folder, ItemDataRole::EnumList).isValid());
}


//// "bitSet" gives the texts for each bit
void  UtModel::testBitSet()
{
    ArnM::setValue( _root + "f/bitSet", QString("B0=Read B1=Write B3=Create"));
    ArnM::setValue( _root + "f/value", 0x9);
    QModelIndex  folder = addFolder("f/");
    add( folder, _root + "f/bitSet");
    add( folder, _root + "f/value");

    QCOMPARE( value( folder).toString(), QString("[ Read | Create ]"));
    QCOMPARE( value( folder, Qt::EditRole).toStringList(), QStringList({"Read", "Create"}));
    QCOMPARE( value( folder, ItemDataRole::EnumList).toStringList(), QStringList({"Read", "Write", "Create"}));
    QVERIFY( value( folder, ItemDataRole::SubEnumNameList).toStringList().isEmpty());

    QVERIFY( _model->setData( _model->index( folder.row(), 1, _rootIndex), QStringList({"Write"})));
    QCOMPARE( ArnM::valueInt( _root + "f/value"), 2);

    ArnM::setValue( _root + "f/bitSet", QString("B1=Changed"));
    QCOMPARE( value( folder).toString(), QString("[ Changed ]"));

    ArnM::destroyLinkLocal( _root + "f/bitSet");
    QTRY_COMPARE( value( folder).toInt(), 2);
}


//// Part of the bits can be an enum of its own
void  UtModel::testBitSetSubEnum()
{
    ArnM::setValue( _root + "f/bitSet", QString("B0=Read B3=Create SE6:B1=Level E0=Low E1=Mid E2=High"));
    ArnM::setValue( _root + "f/value", 0x1 | (2 << 1));
    QModelIndex  folder = addFolder("f/");
    add( folder, _root + "f/bitSet");
    add( folder, _root + "f/value");

    QStringList  texts = value( folder, Qt::EditRole).toStringList();
    QVERIFY( texts.contains("Read"));
    QVERIFY( !texts.contains("Create"));
    QCOMPARE( value( folder, ItemDataRole::EnumList).toStringList(), QStringList({"Read", "Create"}));
    QCOMPARE( value( folder, ItemDataRole::SubEnumNameList).toStringList(), QStringList({"Level"}));
    QCOMPARE( value( folder, ItemDataRole::SubEnumList).toStringList(),
              QStringList({":0:Low", ":0:Mid", ":0:High"}));
    QVERIFY( !_model->data( folder, ItemDataRole::SubEnumNameList).isValid());
    QVERIFY( !_model->data( folder, ItemDataRole::SubEnumList).isValid());
}


//// "property" gives unit and number of decimals
void  UtModel::testProperty()
{
    ArnM::setValue( _root + "f/property", QString("unit=mm prec=2"));
    ArnM::setValue( _root + "f/value", 1.2345);
    QModelIndex  folder = addFolder("f/");
    add( folder, _root + "f/property");
    add( folder, _root + "f/value");

    QCOMPARE( value( folder).toString(), QString("1.23  mm"));
    QCOMPARE( value( folder, Qt::EditRole).toString(), QString("1.23"));  // No unit

    ArnM::setValue( _root + "f/property", QString("unit=V"));
    ArnM::setValue( _root + "f/value", QString("12"));
    QCOMPARE( value( folder).toString(), QString("12  V"));

    ArnM::destroyLinkLocal( _root + "f/property");
    QTRY_COMPARE( value( folder).toString(), QString("12"));
}


//// The picture shows the type of item and what a folder has in it
void  UtModel::testDecoration()
{
    auto  picture = [this]( const QModelIndex& index) {
        return _model->data( index, Qt::DecorationRole).value<QPixmap>().toImage();
    };
    auto  file = []( const QString& name) { return QPixmap("://pic/" + name + ".png").toImage(); };

    {
        ArnItem  pipe;
        pipe.addMode( Arn::ObjectMode::Pipe);
        pipe.open( _root + "pipe");
        ArnItem  bidir;
        bidir.addMode( Arn::ObjectMode::BiDir);
        bidir.open( _root + "bidir");
        QCOMPARE( picture( add( _rootIndex, _root + "pipe")), file("pipe"));
        QCOMPARE( picture( add( _rootIndex, _root + "bidir")), file("document_valid"));
    }
    QCOMPARE( picture( add( _rootIndex, _root + "doc")), file("document"));

    QModelIndex  folder = addFolder("f/");
    QCOMPARE( picture( folder), file("folder"));
    add( folder, _root + "f/leaf");
    QCOMPARE( picture( folder), file("documents"));
    add( folder, _root + "f/sub/");
    QCOMPARE( picture( folder), file("folder_document"));
    _model->fetchMore( folder);
    add( folder, _root + "f/leaf");
    add( folder, _root + "f/sub/");
    QCOMPARE( picture( folder), file("folder_document"));

    QVERIFY( !value( folder, Qt::DecorationRole).isValid());  // Only in column 0
}


//// Names with a leading "." and the provider end of a bidirectional item can be hidden
void  UtModel::testHidden()
{
    QSignalSpy  spyHidden( _model, SIGNAL(hiddenRow(int,QModelIndex,bool)));
    add( _rootIndex, _root + "normal");
    QCOMPARE( spyHidden.count(), 0);

    QModelIndex  dot = add( _rootIndex, _root + ".dot");
    QVERIFY( dot.isValid());
    QCOMPARE( spyHidden.count(), 1);
    QCOMPARE( spyHidden.takeFirst().at(2).toBool(), true);

    QModelIndex  bidir = add( _rootIndex, _root + "bi!");
    QCOMPARE( spyHidden.count(), 1);
    QCOMPARE( spyHidden.takeFirst().at(2).toBool(), false);
    QCOMPARE( _model->data( bidir, ArnModel::Role::Hidden).toBool(), false);
    spyHidden.clear();
    _model->setHideBidir( true);
    QCOMPARE( _model->data( bidir, ArnModel::Role::Hidden).toBool(), true);
    QCOMPARE( spyHidden.count(), 1);
    QCOMPARE( spyHidden.at(0).at(0).toInt(), bidir.row());
    QCOMPARE( spyHidden.at(0).at(2).toBool(), true);
}


//// A changed value or mode in the Arn tree is told to the view
void  UtModel::testItemChange()
{
    QModelIndex  leaf = add( _rootIndex, _root + "v");
    QSignalSpy  spyChanged( _model, SIGNAL(dataChanged(QModelIndex,QModelIndex)));

    ArnM::setValue( _root + "v", QString("changed"));
    QTRY_COMPARE( spyChanged.count(), 1);
    QModelIndex  index = spyChanged.takeFirst().at(0).toModelIndex();
    QCOMPARE( index.row(), leaf.row());
    QCOMPARE( index.column(), 1);

    ArnItem  item( _root + "v");
    item.addMode( Arn::ObjectMode::Save);
    QTRY_VERIFY( spyChanged.count() >= 1);
    QCOMPARE( spyChanged.at(0).at(0).toModelIndex().column(), 0);
}


//// A destroyed item is removed from the tree
void  UtModel::testItemDestroyed()
{
    add( _rootIndex, _root + "a");
    add( _rootIndex, _root + "b/");
    add( _rootIndex, _root + "c");
    QCOMPARE( _model->rowCount( _rootIndex), 3);
    QSignalSpy  spyRemoved( _model, SIGNAL(rowsRemoved(QModelIndex,int,int)));

    ArnM::destroyLinkLocal( _root + "a");
    QTRY_COMPARE( _model->rowCount( _rootIndex), 2);
    QCOMPARE( spyRemoved.count(), 1);
    QCOMPARE( spyRemoved.at(0).at(1).toInt(), 0);
    ArnM::destroyLinkLocal( _root + "b/");
    QTRY_COMPARE( _model->rowCount( _rootIndex), 1);
    QVERIFY( child( _rootIndex, _root + "c").isValid());
}


//// Shows a path that isn't reported by the server, e.g. available without login
void  UtModel::testFakePath()
{
    _model->doFakePath("");
    _model->doFakePath("/fake/one/");
    QModelIndex  fake = child( QModelIndex(), "/@host/fake/");
    QVERIFY( fake.isValid());
    QModelIndex  one = child( fake, "/@host/fake/one/");
    QVERIFY( one.isValid());
    QVERIFY( _model->canFetchMore( one));  // Last level is expanded by the user
    ArnM::destroyLinkLocal("/@host/fake/");
}


void  UtModel::testClear()
{
    add( _rootIndex, _root + "a");
    _model->clear();
    QTRY_COMPARE( _model->rowCount( QModelIndex()), 0);
    QVERIFY( !ArnM::exist( _root + "a"));
    QVERIFY( _model->canFetchMore( QModelIndex()));  // Can be expanded again
}


QObject*  newUtModel()  { return new UtModel; }

#include "UtModel.moc"

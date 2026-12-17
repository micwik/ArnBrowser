// A main window under test, for the tests with a server (ArnBrowserUtest2/3)

#ifndef UTMAIN_HPP
#define UTMAIN_HPP

#include "UtestCommon.hpp"
#include "MainWindow.hpp"
#include "ArnModel.hpp"
#include "LoginDialog.hpp"
#include <QAbstractButton>
#include <QAction>
#include <QCheckBox>
#include <QContextMenuEvent>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QTreeView>


//// Main window with functions to use it like a user. The paths are as on the server.
class UtMain
{
public:
    UtMain()
    {
        win.show();
        view = utChild<QTreeView>( &win, "arnView");
    }

    ~UtMain()
    {
        if (isConnected()) {
            click("connectButton");
            (void) QTest::qWaitFor( [this]() { return button("connectButton")->isEnabled(); }, 3000);
        }
        utCloseWindows( &win);
    }

    //! Start from default settings
    static void  clearSettings()
    {
        QSettings("MicTron", "ArnBrowser").clear();
    }

    QAbstractButton*  button( const char* name)  const  { return utChild<QAbstractButton>( &win, name); }
    QLineEdit*  edit( const char* name)  const  { return utChild<QLineEdit>( &win, name); }

    void  click( const char* name)
    {
        QTest::mouseClick( button( name), Qt::LeftButton);
    }

    void  startConnect( int port)
    {
        edit("hostEdit")->setText("127.0.0.1");
        utChild<QSpinBox>( &win, "portEdit")->setValue( port);
        click("connectButton");
    }

    //! Fully connected, with the top folders in the view
    bool  connectTo( int port)
    {
        startConnect( port);
        return waitTree();
    }

    bool  waitTree()
    {
        return QTest::qWaitFor( [this]() { return isConnected() && index("/server/").isValid(); }, 5000);
    }

    bool  isConnected()  const
    {
        return view->isEnabled() && button("connectButton")->isChecked();
    }

    ArnModel*  model()  const  { return qobject_cast<ArnModel*>( view->model()); }

    //! Index for a path already in the model
    QModelIndex  index( const QString& path, const QModelIndex& parent = QModelIndex())  const
    {
        if (!model())  return QModelIndex();
        for (int i = 0; i < model()->rowCount( parent); ++i) {
            QModelIndex  child = model()->index( i, 0, parent);
            QString  childPath = pathOf( child);
            if (childPath == path)  return child;
            if (childPath.endsWith('/') && path.startsWith( childPath))
                return index( path, child);
        }
        return QModelIndex();
    }

    QString  pathOf( const QModelIndex& index)  const
    {
        return model()->data( index, ArnModel::Role::Path).toString().mid( QString("/@host").size());
    }

    //! Index for a path, the folders above it are expanded and fetched from the server
    QModelIndex  expandTo( const QString& path)
    {
        int  pos = path.indexOf('/', 1) + 1;
        while ((pos > 0) && (pos < path.size())) {
            QModelIndex  folder = waitIndex( path.left( pos));
            if (!folder.isValid())  return QModelIndex();
            view->expand( folder);
            pos = path.indexOf('/', pos) + 1;
        }
        QModelIndex  found = waitIndex( path);
        if (found.isValid())
            view->scrollTo( found);
        return found;
    }

    QModelIndex  waitIndex( const QString& path)
    {
        (void) QTest::qWaitFor( [&]() { return index( path).isValid(); }, 3000);
        return index( path);
    }

    //! The row and all folders above it are shown
    bool  isShown( const QString& path)  const
    {
        QModelIndex  i = index( path);
        if (!i.isValid())  return false;
        for (; i.isValid(); i = i.parent()) {
            if (view->isRowHidden( i.row(), i.parent()))  return false;
        }
        return true;
    }

    //! The row isn't hidden itself, a folder above it can be
    bool  isRowShown( const QString& path)  const
    {
        QModelIndex  i = index( path);
        return i.isValid() && !view->isRowHidden( i.row(), i.parent());
    }

    //! Click the row in the tree
    void  select( const QString& path)
    {
        QModelIndex  i = expandTo( path);
        if (i.isValid())
            QTest::mouseClick( view->viewport(), Qt::LeftButton, Qt::NoModifier, view->visualRect( i).center());
    }

    //! Open the context menu for a path (empty for outside the items)
    QMenu*  openMenu( const QString& path)
    {
        QPoint  pos( view->viewport()->width() - 2, view->viewport()->height() - 2);
        if (!path.isEmpty())
            pos = view->visualRect( expandTo( path)).center();
        QTest::mouseClick( view->viewport(), Qt::RightButton, Qt::NoModifier, pos);  // Gets current
        QContextMenuEvent  event( QContextMenuEvent::Mouse, pos, view->viewport()->mapToGlobal( pos));
        QApplication::sendEvent( view->viewport(), &event);
        return qobject_cast<QMenu*>( QApplication::activePopupWidget());
    }

    //! The alternatives in the context menu for a path
    QStringList  menuTexts( const QString& path)
    {
        QMenu*  menu = openMenu( path);
        QStringList  texts;
        if (!menu)  return texts;
        const QList<QAction*>  actions = menu->actions();
        for (QAction* action : actions)
            texts += action->text();
        menu->close();
        return texts;
    }

    //! Select in the context menu for a path, false if there is no such alternative
    bool  menuSelect( const QString& path, const QString& text)
    {
        QMenu*  menu = openMenu( path);
        if (!menu)  return false;
        const QList<QAction*>  actions = menu->actions();
        for (QAction* action : actions) {
            if (action->text() != text)  continue;
            menu->close();
            action->trigger();
            return true;
        }
        menu->close();
        return false;
    }

    //! Filter as when Enter is pressed in the filter field
    void  filter( const QString& text)
    {
        edit("filterEdit")->setText( text);
        QTest::keyClick( edit("filterEdit"), Qt::Key_Return);
    }

    MainWindow  win;
    QTreeView*  view;
};

#endif // UTMAIN_HPP

// Copyright (C) 2010-2021 Michael Wiklund.
// All rights reserved.
// Contact: arnlib@wiklunden.se
//
// This file is part of the ArnLib - Active Registry Network.
// Parts of ArnLib depend on Qt and/or other libraries that have their own
// licenses. Usage of these other libraries is subject to their respective
// license agreements.
//
// GNU General Public License Usage
// This file may be used under the terms of the GNU General Public
// License version 3.0 as published by the Free Software Foundation and appearing
// in the file LICENSE_GPL.txt included in the packaging of this file.
//
// Other Usage
// Alternatively, this file may be used in accordance with the terms and conditions
// contained in a signed written agreement between you and Michael Wiklund.
//
// This program is distributed in the hope that it will be useful, but WITHOUT ANY
// WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
// PARTICULAR PURPOSE.  See the GNU Lesser General Public License for more details.
//

#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include <QMainWindow>
#include <QTreeView>
#include <QPersistentModelIndex>
#include "ArnModel.hpp"
#include "Connector.hpp"

class MultiDelegate;
class ChatServWindow;
class SettingsHandler;
class QSettings;
class QCloseEvent;
class QLabel;
class QLineEdit;
class QGraphicsColorizeEffect;
class QPoint;
class QTimer;

namespace Ui {
    class MainWindow;
}


class MainWindow : public QMainWindow
{
    Q_OBJECT

    enum FilterState {
        Init,
        FindMatches,
        ExpandNextMatch,
        ExpandNextFolder,
        WaitingForExpand,
        FilterTree
    };

public:
    MainWindow( QWidget* parent = 0);
    ~MainWindow();

private slots:
    void  onItemClick( const QModelIndex &index);
    void  onItemEditTrigg( const QModelIndex& index);
    void  doClientStateChanged( int status);
    void  doStartLogin( int contextCode);
    void  doEndLogin( int resultCode);
    void  doRinfo( int type, const QByteArray& data);
    void  clientError( QString errorText);
    void  on_connectButton_clicked();
    void  on_discoverButton_clicked();
    void  on_chatButton_clicked();
    void  on_terminalButton_clicked();
    void  on_logButton_clicked();
    void  on_editButton_clicked();
    void  on_runButton_clicked();
    void  on_manageButton_clicked();
    void  on_releaseButton_clicked();
    void  on_vcsButton_clicked();
    void  on_settingsButton_clicked();
    void  on_viewHidden_clicked();
    void  on_hideBidir_clicked();
    void  on_loadBinfile();
    void  on_saveBinfile();
    void  on_setBits();
    void  onContextMenuRequested( const QPoint& pos);
    void  errorLog( QString errText);
    void  readSettings();
    void  writeSettings();
    //void  dataChanged( const QModelIndex& topLeft, const QModelIndex& bottomRight);
    void  updateHidden( int row, QModelIndex parent, bool isHidden);
    void  updateFilterIndex( QModelIndex index);
    void  onKillRequest();
    void  onChatReceived( const QString& text, int prioType);
    void  doChatAdd( const QString& text);
    void  doAbortKillRequest();
    void  doChatButtonEffect();
    void  commandLsReply( const QStringList& subItems, const QString& path);
    void  stopFiltering();
    void  startFiltering();
    void  expandedReply( QModelIndex index);
    void  rowInserted( QModelIndex index, int row);

protected:
    void changeEvent( QEvent *e);
    void closeEvent( QCloseEvent *event);

private:
    void  doPostLoginCancel();
    void  connection( bool isConnect);
    void  setConnectionState( bool isConnect);
    void  setConnectOffGui();
    void  setFuncButtonOffGui();
    void  updateHiddenTree( const QModelIndex& index);
    bool  matchesFilter( const QString& string);
    void  setFilterText( const QString& filterText = "");
    void  doEmptyFiltering();
    void  doFiltering();
    void  expandNextFolder(const int row = 0 );
    void  handleFiltering();
    void  expandPath( const QString& path );
    void  expandIndexIfMatchingFilter(const QModelIndex index);
    void  filterTree( const QModelIndex& index);
    void  setChatButEff( bool isOn);
    void  setCurItemPath( const QString& path = QString());

    Ui::MainWindow*  _ui;

    ChatServWindow*  _chatServWin;
    QGraphicsColorizeEffect*  _chatButEff;
    QTimer*  _timerChatButEff;
    QTimer*  _timerStopFiltering;
    int  _countChatButEff;

    MultiDelegate*  _delegate;
    ArnModel*  _arnModel;
    ArnClient*  _arnClient;
    Connector*  _connector;

    SettingsHandler*  _settings;
    QSettings*  _appSettings;
    QString  _curItemPath;
    QString  _curFilterText;
    QStringList _filterSearchPaths;
    QStringList _filterMatchPaths;
    QStringList _foldersToExpand;
    FilterState _filterState;
    QPersistentModelIndex  _lastIndexMatch;
    bool  _lastIndexMatchIsRoot;
    int  _curIndexRowNr;
    int  _nrIndexRows;
    int  _pathWidth;
    bool  _isConnect;
    bool  _wasContact;
    bool  _wasConnect;
    bool  _runPostLoginCancel;
    bool  _isLoginCancel;
    bool  _isLoginDialog;
    int  _loginContextCode;
};

#endif // MAINWINDOW_HPP

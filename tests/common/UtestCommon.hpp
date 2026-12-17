// Common helpers for the ArnBrowser tests (ArnBrowserUtest1/2/3, ArnBrowserTestAll)
// UtMsgCatch, UtTotals and utRunTests are the same as in the ArnLib tests.

#ifndef UTESTCOMMON_HPP
#define UTESTCOMMON_HPP

#include <ArnInc/ArnM.hpp>
#include <ArnInc/ArnItem.hpp>
#include <QtTest>
#include <QApplication>
#include <QWidget>
#include <QDialog>
#include <QFileDialog>
#include <QLineEdit>
#include <QSettings>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QProcess>
#include <QPointer>
#include <QTimer>
#include <QElapsedTimer>
#include <QMutex>
#include <QMutexLocker>
#include <QRegularExpression>
#include <functional>
#include <utility>
#include <cstdio>


//// Test environment, created in main() before the QApplication.
/// The tests run without a screen and with the application settings in a temporary folder,
/// so the settings of the user are never touched.
class UtEnv
{
public:
    UtEnv()
    {
        if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
            qputenv("QT_QPA_PLATFORM", "offscreen");
        QSettings::setPath( QSettings::NativeFormat, QSettings::UserScope, dir().path() + "/config");
        QCoreApplication::setAttribute( Qt::AA_DontUseNativeDialogs);
    }

    ~UtEnv()
    {
        dir().remove();
    }

    void  setupApp()
    {
        QApplication::setQuitOnLastWindowClosed( false);
        ArnM::setConsoleError( false);
    }

    //! False where the main window settings can't be moved (e.g. registry), don't use it then
    static bool  isSettingsIsolated()
    {
        QSettings  settings("MicTron", "ArnBrowser");  // Same as in MainWindow
        return dir().isValid() && settings.fileName().startsWith( dir().path());
    }

    //! Path of a file in the temporary folder
    static QString  filePath( const QString& name)  { return dir().path() + "/" + name; }

private:
    static QTemporaryDir&  dir()  { static QTemporaryDir  d;  return d; }
};


//// Application settings for a window under test, empty and in a file of its own
class UtSettings : public QSettings
{
public:
    UtSettings() : QSettings( UtEnv::filePath( QString("set%1.ini").arg( nextNum())), QSettings::IniFormat)  {}

private:
    static int  nextNum()  { static int  num = 0;  return ++num; }
};


//// Named widget of a window, the names are from the .ui files
template <class T>
T*  utChild( const QWidget* window, const char* name)
{
    T*  child = window->findChild<T*>( QString::fromLatin1( name));
    if (!child)
        qFatal("No child \"%s\" in %s", name, window->metaObject()->className());
    return child;
}


//// All visible top level windows of the given class
template <class T>
QList<T*>  utWindows()
{
    QList<T*>  found;
    const QWidgetList  widgets = QApplication::topLevelWidgets();
    for (QWidget* widget : widgets) {
        T*  w = qobject_cast<T*>( widget);
        if (w && w->isVisible())
            found += w;
    }
    return found;
}


//// A visible top level window of the given class, waits for it. Null when it doesn't come.
template <class T>
T*  utWindow( int timeoutMs = 3000)
{
    (void) QTest::qWaitFor( []() { return !utWindows<T>().isEmpty(); }, timeoutMs);
    return utWindows<T>().value(0);
}


//// Close all windows, and delete those not deleting themselves. Used before their settings are
/// deleted. With keep, that window is only closed.
inline void  utCloseWindows( QWidget* keep = nullptr)
{
    const QWidgetList  widgets = QApplication::topLevelWidgets();
    for (QWidget* widget : widgets) {
        if (widget->isVisible())
            widget->close();
    }
    QTest::qWait( 1);  // Let the windows be deleted
    const QWidgetList  leftWidgets = QApplication::topLevelWidgets();
    for (QWidget* widget : leftWidgets) {
        if ((widget != keep) && !widget->parent() && (widget->windowType() != Qt::Desktop))
            widget->deleteLater();
    }
    QTest::qWait( 1);
}


//// Answer to a file dialog: give the file name and accept
inline std::function<void(QFileDialog*)>  utChooseFile( const QString& fileName)
{
    return [fileName]( QFileDialog* dialog) {
        utChild<QLineEdit>( dialog, "fileNameEdit")->setText( fileName);
        QMetaObject::invokeMethod( dialog, "accept");
    };
}


//// Answers the modal dialogs that otherwise would wait for a user.
/// Each answer() is used once and in order. A dialog of another type than the next answer, or
/// not closed by its answer, is closed and noted in unexpected().
class UtDialogs : public QObject
{
public:
    UtDialogs()
    {
        connect( &_timer, &QTimer::timeout, this, [this]() { check(); });
        _timer.start( 20);
    }

    template <class T>
    void  answer( std::function<void(T*)> fn)
    {
        _answers += [fn]( QWidget* widget) {
            T*  dialog = qobject_cast<T*>( widget);
            if (!dialog)  return false;
            fn( dialog);
            return true;
        };
    }

    bool  isAllDone()  const  { return _answers.isEmpty() && _unexpected.isEmpty(); }
    QStringList  unexpected()  const  { return _unexpected; }

private:
    void  check()
    {
        QWidget*  widget = QApplication::activeModalWidget();
        if (!widget || !widget->isVisible())  return;

        if (widget == _last) {  // Answered, but not closed
            if (++_lastCount < 50)  return;
        }
        else {
            _last      = widget;
            _lastCount = 0;
            if (!_answers.isEmpty()) {
                std::function<bool(QWidget*)>  fn = _answers.takeFirst();
                if (fn( widget))  return;
            }
        }
        _last = nullptr;
        _unexpected += QString( widget->metaObject()->className()) + ": " + widget->windowTitle();
        widget->close();
    }

    QTimer  _timer;
    QList<std::function<bool(QWidget*)>>  _answers;
    QStringList  _unexpected;
    QPointer<QWidget>  _last;
    int  _lastCount = 0;
};


//// The helper program ArnBrowserTestServer, stopped when deleted
class UtServer
{
public:
    ~UtServer()  { stop(); }

    bool  start( const QStringList& args = QStringList())
    {
        _proc.setProcessChannelMode( QProcess::ForwardedErrorChannel);
        _proc.start( UT_SERVERPATH, args);
        QByteArray  out;
        QElapsedTimer  timer;
        timer.start();
        while ((timer.elapsed() < 5000) && !out.contains('\n')) {
            if (!_proc.waitForReadyRead( 5000))  break;
            out += _proc.readAllStandardOutput();
        }
        if (!out.startsWith("PORT="))  return false;
        _port = out.mid(5).trimmed().toInt();
        return _port > 0;
    }

    void  stop()
    {
        if (_proc.state() == QProcess::NotRunning)  return;
        _proc.closeWriteChannel();  // The server quits at the end of its input
        if (!_proc.waitForFinished( 3000)) {
            _proc.kill();
            _proc.waitForFinished( 1000);
        }
    }

    int  port()  const  { return _port; }

private:
    QProcess  _proc;
    int  _port = 0;
};


//// Collects qWarning()/qDebug() messages while alive (also from other threads)
class UtMsgCatch
{
public:
    UtMsgCatch()
    {
        QMutexLocker  lock( &mutex());
        list().clear();
        _old = qInstallMessageHandler( &UtMsgCatch::handler);
        oldHandler() = _old;
    }

    ~UtMsgCatch()
    {
        qInstallMessageHandler( _old);
    }

    QStringList  messages()  const
    {
        QMutexLocker  lock( &mutex());
        return list();
    }

    bool  contains( const QString& part)  const
    {
        for (const QString& m : messages())
            if (m.contains( part))  return true;
        return false;
    }

private:
    static void  handler( QtMsgType type, const QMessageLogContext& ctx, const QString& msg)
    {
        {
            QMutexLocker  lock( &mutex());
            list() += msg;
        }
        if (oldHandler())  oldHandler()( type, ctx, msg);
    }

    static QMutex&  mutex()  { static QMutex  m;  return m; }
    static QStringList&  list()  { static QStringList  l;  return l; }
    static QtMessageHandler&  oldHandler()  { static QtMessageHandler  h = nullptr;  return h; }

    QtMessageHandler  _old;
};

//// Result of one test class, from its QtTest "Totals:" line
struct UtTotals
{
    QString  name;  // Class name
    int  pass = 0;
    int  fail = 0;
    int  skip = 0;
    int  blacklist = 0;
    qint64  ms = 0;
    bool  valid = false;  // Totals line found
};


//// Run several QtTest classes in this one process.
/// Test function names given on the command line are only passed to the classes that
/// have them, so e.g. "ArnBrowserUtest1 testMath" works. Options are passed to all classes.
/// With totals, the result of each run class is appended there (an extra txt logger to a
/// temporary file gives its "Totals:" line), the console output is kept.
inline int  utRunTests( const QList<QObject*>& tests, int argc, char* argv[],
                        QList<UtTotals>* totals = nullptr)
{
    static const char*  optWithValue[] = { "-o", "-maxwarnings", "-iterations", "-median",
                                           "-minimumvalue", "-minimumtotal", "-eventdelay",
                                           "-keydelay", "-mousedelay", "-repeat", nullptr };
    QList<QByteArray>  opts;   // Options with their values
    QList<QByteArray>  funcs;  // Test function names (with optional :tag)
    for (int i = 1; i < argc; ++i) {
        QByteArray  a( argv[i]);
        if (a.startsWith('-')) {
            opts += a;
            for (int k = 0; optWithValue[k]; ++k) {
                if ((a == optWithValue[k]) && (i + 1 < argc)) {
                    opts += QByteArray( argv[++i]);
                    break;
                }
            }
        }
        else
            funcs += a;
    }

    if (totals) {  // Keep the console logger when adding the totals logger
        static const char*  fmtFlags[] = { "-txt", "-csv", "-xml", "-lightxml", "-junitxml",
                                           "-teamcity", "-tap", nullptr };
        bool  hasOut = opts.contains("-o");
        for (int i = 0; !hasOut && (i < opts.size()); ++i) {
            for (int k = 0; fmtFlags[k]; ++k) {
                if (opts.at(i) == fmtFlags[k]) {
                    opts[i] = "-o";  // Old style format flag to console logger
                    opts.insert( i + 1, QByteArray("-,") + QByteArray( fmtFlags[k] + 1));
                    hasOut = true;
                    break;
                }
            }
        }
        if (!hasOut)
            opts << "-o" << "-,txt";
    }

    int  status = 0;
    QList<QByteArray>  unknown = funcs;  // Not found in any class
    for (QObject* t : tests) {
        QList<QByteArray>  myFuncs;
        for (const QByteArray& f : std::as_const( funcs)) {
            QByteArray  name = f.left( f.indexOf(':') < 0 ? f.size() : f.indexOf(':'));
            if (t->metaObject()->indexOfMethod( name + "()") >= 0) {
                myFuncs += f;
                unknown.removeAll( f);
            }
        }
        if (!funcs.isEmpty() && myFuncs.isEmpty())  continue;  // Nothing selected in this class

        QList<QByteArray>  args;
        args << QByteArray( argv[0]) << opts;
        QTemporaryFile  totFile;
        if (totals && totFile.open())
            args << "-o" << (QFile::encodeName( totFile.fileName()) + ",txt");
        args << myFuncs;
        QVector<char*>  argp;
        for (int i = 0; i < args.size(); ++i)
            argp += args[i].data();
        status |= QTest::qExec( t, argp.size(), argp.data());

        if (totals) {
            UtTotals  tot;
            tot.name = QString::fromLatin1( t->metaObject()->className());
            QFile  f( totFile.fileName());
            if (f.open( QIODevice::ReadOnly)) {
                QRegularExpression  re("Totals: (\\d+) passed, (\\d+) failed, (\\d+) skipped, "
                                       "(\\d+) blacklisted, (\\d+)ms");
                QRegularExpressionMatch  m = re.match( QString::fromUtf8( f.readAll()));
                if (m.hasMatch()) {
                    tot.pass      = m.captured(1).toInt();
                    tot.fail      = m.captured(2).toInt();
                    tot.skip      = m.captured(3).toInt();
                    tot.blacklist = m.captured(4).toInt();
                    tot.ms        = m.captured(5).toLongLong();
                    tot.valid     = true;
                }
            }
            totals->append( tot);
        }
    }
    for (const QByteArray& f : std::as_const( unknown)) {
        std::fprintf( stderr, "Unknown test function: %s\n", f.constData());
        status |= 1;
    }
    return status;
}

#endif // UTESTCOMMON_HPP

// Helper program for the ArnBrowser tests: a small Arn server with known data on loopback.
//   ArnBrowserTestServer [--port <port>] [--login] [--encrypt] [--readme <text>]
// Prints "PORT=<port>" when started and quits at the end of its input, i.e. when the test that
// started it is done (or has crashed).
//
// --login    Login is demanded, user "user" with password "pass" has all access
// --encrypt  Encryption is demanded
// --readme   Another value of /free/readme, e.g. to see that it is synced again
//
// Served for the tests:
//   /server/cmd          A command to the server: "chat <text>", "prio <text>" or "kill"
//   /server/chat         Latest chat message from the client
//   /server/abortKill    1 when the client has asked to abort a kill
//   /pipe/echo           A pipe answering "echo <text>"
//   /free/               Available also without login

#include <ArnInc/ArnM.hpp>
#include <ArnInc/ArnItem.hpp>
#include <ArnInc/ArnPipe.hpp>
#include <ArnInc/ArnServer.hpp>
#include <QCoreApplication>
#include <QDate>
#include <QImage>
#include <QPointer>
#include <QThread>
#include <QStringList>
#include <cstdio>


//// Message types of ArnSync, internal in ArnLib
enum MsgType {
    KillRequest      = 1001,
    AbortKillRequest = 1002,
    ChatNormal       = 1008,
    ChatPrio         = 1009
};


static void  setupData()
{
    QImage  picture( 20, 10, QImage::Format_RGB32);
    picture.fill( Qt::red);
    ArnM::setValue("/data/picture", QVariant( picture));
    ArnM::setValue("/test/alpha/value", QString("x"));
    ArnM::setValue("/test/alpha/info", QString("<tt>line1\nline2</tt>"));
    ArnM::setValue("/test/beta/value", QString("x"));
    ArnM::setValue("/deep/one/alphabet/value", QString("x"));
    ArnM::setValue("/other/gamma/value", QString("x"));
    ArnM::setValue("/data/text", QString("some text"));
    ArnM::setValue("/data/count", 5);
    ArnM::setValue("/data/bits", 1);
    ArnM::setValue("/data/date", QVariant( QDate( 2026, 2, 3)));
    ArnM::setValue("/data/blob", QByteArray("blob"));
    ArnM::setValue("/data/Main.qml", QString("import QtQuick 2.0\nRectangle { width: 200; height: 100 }"));
    ArnM::setValue("/.hidden/value", QString("x"));
    ArnM::setValue("/free/readme", QString("free for all"));
    ArnM::setValue("/server/cmd", QString("none"));
    ArnM::setValue("/server/chat", QString("none"));
    ArnM::setValue("/server/abortKill", 0);
}


int  main( int argc, char* argv[])
{
    QCoreApplication  app( argc, argv);
    const QStringList  args = app.arguments();

    setupData();
    int  readmeArg = args.indexOf("--readme");
    if (readmeArg >= 0)
        ArnM::setValue("/free/readme", args.value( readmeArg + 1));

    ArnPipe  echo;
    echo.open("/pipe/echo!");
    QObject::connect( &echo, &ArnPipe::changed, &app,
                      [&echo]( const QByteArray& text) {
        echo = QByteArray("echo " + text);
    });

    ArnServer  server( ArnServer::Type::NetSync);
    server.addFreePath("/free/");
    if (args.contains("--login")) {
        server.setDemandLogin( true);
        server.setNoLoginNets( QStringList());  // Also loopback has to login
        server.addAccess("user", "pass", Arn::Allow( Arn::Allow::All));
    }
    if (args.contains("--encrypt"))
        server.setEncryptPolicy( Arn::EncryptPolicy( Arn::EncryptPolicy::MustHave));

    QPointer<ArnServerSession>  session;  // The latest one
    QObject::connect( &server, &ArnServer::newSession, &app, [&]() {
        session = server.getSession();
        QObject::connect( session.data(), &ArnServerSession::messageReceived, &app,
                          []( int type, const QByteArray& data) {
            if (type == ChatNormal)
                ArnM::setValue("/server/chat", QString::fromUtf8( data));
            else if (type == AbortKillRequest)
                ArnM::setValue("/server/abortKill", 1);
        });
    });

    ArnItem  cmd("/server/cmd");
    QObject::connect( &cmd, qOverload<const QString&>(&ArnItem::changed), &app,
                      [&session]( const QString& text) {
        if (!session)  return;
        if (text == "kill")
            session->sendMessage( KillRequest);
        else if (text.startsWith("chat "))
            session->sendMessage( ChatNormal, text.mid(5).toUtf8());
        else if (text.startsWith("prio "))
            session->sendMessage( ChatPrio, text.mid(5).toUtf8());
    });

    int  portArg = args.indexOf("--port");
    server.start( portArg < 0 ? 0 : args.value( portArg + 1).toInt(), QHostAddress::LocalHost);
    std::printf( "PORT=%d\n", server.port());
    std::fflush( stdout);

    //// Wait for the end of input in a thread
    QThread*  inputThread = QThread::create( []() { while (std::getchar() != EOF)  {} });
    QObject::connect( inputThread, &QThread::finished, &app, &QCoreApplication::quit);
    inputThread->start();

    int  status = app.exec();
    inputThread->wait();
    delete inputThread;
    return status;
}

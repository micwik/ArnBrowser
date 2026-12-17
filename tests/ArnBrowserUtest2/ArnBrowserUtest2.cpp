// ArnBrowser unit tests 2: the main window connected over loopback to ArnBrowserTestServer.

#include "../common/UtestCommon.hpp"

QObject*  newUtConnect();
QObject*  newUtTree();


QList<QObject*>  arnBrowserUtest2Tests()
{
    QList<QObject*>  tests;
    tests += newUtConnect();
    tests += newUtTree();
    return tests;
}


#ifndef ARNUTEST_ALL
//// All test classes run in this one process, one after another
int  main( int argc, char* argv[])
{
    UtEnv  env;
    QApplication  app( argc, argv);
    env.setupApp();
    QList<QObject*>  tests = arnBrowserUtest2Tests();
    int  status = utRunTests( tests, argc, argv);
    qDeleteAll( tests);
    return status;
}
#endif

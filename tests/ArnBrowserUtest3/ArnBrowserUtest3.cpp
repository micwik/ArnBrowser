// ArnBrowser unit tests 3: the Discover window. Needs a running mDNS daemon, skipped without it.

#include "../common/UtestCommon.hpp"

QObject*  newUtDiscover();


QList<QObject*>  arnBrowserUtest3Tests()
{
    QList<QObject*>  tests;
    tests += newUtDiscover();
    return tests;
}


#ifndef ARNUTEST_ALL
//// All test classes run in this one process, one after another
int  main( int argc, char* argv[])
{
    UtEnv  env;
    QApplication  app( argc, argv);
    env.setupApp();
    QList<QObject*>  tests = arnBrowserUtest3Tests();
    int  status = utRunTests( tests, argc, argv);
    qDeleteAll( tests);
    return status;
}
#endif

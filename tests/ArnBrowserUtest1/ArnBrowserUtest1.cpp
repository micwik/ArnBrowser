// ArnBrowser unit tests 1: no network. Helper classes, the tree model, the cell editors and each
// window on its own, with local Arn data and made up replies.

#include "../common/UtestCommon.hpp"

QObject*  newUtHelper();
QObject*  newUtModel();
QObject*  newUtDelegate();
QObject*  newUtWindow();
QObject*  newUtPersistWin();


QList<QObject*>  arnBrowserUtest1Tests()
{
    QList<QObject*>  tests;
    tests += newUtHelper();
    tests += newUtModel();
    tests += newUtDelegate();
    tests += newUtWindow();
    tests += newUtPersistWin();
    return tests;
}


#ifndef ARNUTEST_ALL
//// All test classes run in this one process, one after another
int  main( int argc, char* argv[])
{
    UtEnv  env;
    QApplication  app( argc, argv);
    env.setupApp();
    QList<QObject*>  tests = arnBrowserUtest1Tests();
    int  status = utRunTests( tests, argc, argv);
    qDeleteAll( tests);
    return status;
}
#endif

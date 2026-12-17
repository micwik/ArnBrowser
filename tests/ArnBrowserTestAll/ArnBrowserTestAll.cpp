// ArnBrowser tests, all in one program: the test classes of ArnBrowserUtest1, ArnBrowserUtest2
// and ArnBrowserUtest3 (when built with it) run in this one process, one after another.
// A single test function can be given by name, e.g. "ArnBrowserTestAll testFilter".
// At the end a summary gives the totals of each test program and the grand total.

#include "../common/UtestCommon.hpp"
#include <QSet>

QList<QObject*>  arnBrowserUtest1Tests();
QList<QObject*>  arnBrowserUtest2Tests();
#ifdef ARNBROWSERUTEST3
QList<QObject*>  arnBrowserUtest3Tests();
#endif


struct TestGroup
{
    QString  name;
    QSet<QString>  classNames;
};


static void  addGroup( QList<TestGroup>& groups, QList<QObject*>& tests,
                       const QString& name, const QList<QObject*>& groupTests)
{
    TestGroup  g;
    g.name = name;
    for (QObject* t : groupTests)
        g.classNames.insert( QString::fromLatin1( t->metaObject()->className()));
    groups += g;
    tests  += groupTests;
}


static void  printTotalLine( const QString& name, const UtTotals& tot, int classes)
{
    std::printf( "%-16s: %5d passed, %3d failed, %3d skipped, %3d blacklisted, %7lldms  (%d %s)\n",
                 qPrintable( name), tot.pass, tot.fail, tot.skip, tot.blacklist,
                 static_cast<long long>( tot.ms), classes, classes == 1 ? "class" : "classes");
}


static void  addTotals( UtTotals& sum, const UtTotals& tot)
{
    sum.pass      += tot.pass;
    sum.fail      += tot.fail;
    sum.skip      += tot.skip;
    sum.blacklist += tot.blacklist;
    sum.ms        += tot.ms;
}


//// Summary of all run classes, false if any class has failures or no totals
static bool  printSummary( const QList<TestGroup>& groups, const QList<UtTotals>& totals)
{
    UtTotals  grand;
    int  grandClasses = 0;
    QStringList  failed;
    QStringList  noTotals;

    std::printf( "********* ArnBrowserTestAll summary *********\n");
    for (const TestGroup& g : groups) {
        UtTotals  sum;
        int  classes = 0;
        for (const UtTotals& tot : totals) {
            if (!g.classNames.contains( tot.name))  continue;
            ++classes;
            addTotals( sum, tot);
            if (!tot.valid)
                noTotals += tot.name;
            else if (tot.fail)
                failed += QString("%1 (%2)").arg( tot.name).arg( tot.fail);
        }
        if (!classes)  continue;  // Nothing run in this group
        printTotalLine( g.name, sum, classes);
        addTotals( grand, sum);
        grandClasses += classes;
    }
    printTotalLine("Total", grand, grandClasses);
    if (!failed.isEmpty())
        std::printf( "Failed    : %s\n", qPrintable( failed.join(", ")));
    if (!noTotals.isEmpty())
        std::printf( "No totals : %s\n", qPrintable( noTotals.join(", ")));
    std::printf( "********* Finished ArnBrowserTestAll summary *********\n");
    std::fflush( stdout);

    return failed.isEmpty() && noTotals.isEmpty();
}


int  main( int argc, char* argv[])
{
    UtEnv  env;
    QApplication  app( argc, argv);
    env.setupApp();
    QList<TestGroup>  groups;
    QList<QObject*>  tests;
    addGroup( groups, tests, "ArnBrowserUtest1", arnBrowserUtest1Tests());
    addGroup( groups, tests, "ArnBrowserUtest2", arnBrowserUtest2Tests());
#ifdef ARNBROWSERUTEST3
    addGroup( groups, tests, "ArnBrowserUtest3", arnBrowserUtest3Tests());
#endif

    QList<UtTotals>  totals;
    int  status = utRunTests( tests, argc, argv, &totals);
    if (!printSummary( groups, totals))
        status |= 1;
    qDeleteAll( tests);
    return status;
}

// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "cleanerpathpolicy.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace CleanerPathPolicy;

class TestCleanerPathPolicy : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;
    QString m_root;
    QStringList m_logs;
    QStringList m_archives;

private Q_SLOTS:
    void initTestCase()
    {
        m_root = QFileInfo(m_tmp.path()).canonicalFilePath();
        QVERIFY(QDir(m_root).mkpath("log"));
        QVERIFY(QDir(m_root).mkpath("archives/partial"));
        QVERIFY(QDir(m_root).mkpath("etc"));
        QVERIFY(QFile::link(m_root + "/etc", m_root + "/linked"));
        m_logs = QStringList{ m_root + "/log/syslog", m_root + "/linked/syslog" };
        m_archives = QStringList{ m_root + "/archives", m_root + "/linked" };
    }

    void systemPaths_data()
    {
        QTest::addColumn<QString>("path");
        QTest::addColumn<bool>("allowed");
        QTest::newRow("rotated log") << "/log/syslog.1" << true;
        QTest::newRow("compressed log") << "/log/syslog.2.gz" << true;
        QTest::newRow("dated log") << "/log/syslog-20240101" << true;
        QTest::newRow("deb") << "/archives/foo_1.0_amd64.deb" << true;
        QTest::newRow("active log") << "/log/syslog" << false;
        QTest::newRow("unlisted log") << "/log/auth.log.1" << false;
        QTest::newRow("prefix only") << "/log/syslogother" << false;
        QTest::newRow("apt lock") << "/archives/lock" << false;
        QTest::newRow("subdirectory") << "/archives/partial/a.deb" << false;
        QTest::newRow("other file") << "/etc/passwd" << false;
        QTest::newRow("dot dot") << "/log/syslog.d/../../etc/passwd" << false;
        QTest::newRow("dot dot deb") << "/archives/../etc/a.deb" << false;
        QTest::newRow("symlinked archive dir") << "/linked/a.deb" << false;
        QTest::newRow("symlinked log dir") << "/linked/syslog.1" << false;
    }

    void systemPaths()
    {
        QFETCH(QString, path);
        QFETCH(bool, allowed);
        QCOMPARE(isSystemCleanable(m_root + path, m_logs, m_archives), allowed);
    }

    void rejectsRelativeAndEmpty()
    {
        QVERIFY(!isSystemCleanable("", m_logs, m_archives));
        QVERIFY(!isSystemCleanable("syslog.1", m_logs, m_archives));
        QVERIFY(!isSystemCleanable("/etc/passwd", m_logs));
    }

    void journal()
    {
        QVERIFY(isJournalFile("/var/log/journal/abc/system.journal"));
        QVERIFY(!isJournalFile("/tmp/var/log/journal/x"));
        QVERIFY(!isJournalFile("/var/log/journal/../../../etc/passwd"));
    }

    void userPaths()
    {
        QVERIFY(isUserCleanable("/home/u/.cache/a", "/home/u"));
        QVERIFY(!isUserCleanable("/home/u", "/home/u"));
        QVERIFY(!isUserCleanable("/home/user2/a", "/home/u"));
        QVERIFY(!isUserCleanable("/home/u/../v/a", "/home/u"));
        QVERIFY(!isUserCleanable("/etc/passwd", "/"));
        QVERIFY(!isUserCleanable("/etc/passwd", ""));
    }

    void userCacheInAnotherDisk()
    {
        QVERIFY(QDir(m_root).mkpath("home"));
        QVERIFY(QDir(m_root).mkpath("disk/cache"));
        QVERIFY(QFile::link(m_root + "/disk/cache", m_root + "/home/.cache"));
        QVERIFY(isUserCleanable(m_root + "/home/.cache/a", m_root + "/home"));
    }

    void shippedLogList()
    {
        const QStringList bases = loadLogBases(QStringLiteral(CLEANER_WHITE_JSON));
        QVERIFY(bases.contains("/var/log/syslog"));
        QVERIFY(loadLogBases(m_root + "/missing.json").isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestCleanerPathPolicy)
#include "tst_cleanerpathpolicy.moc"

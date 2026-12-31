// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "securitypkgnamesql.h"
#include "trashcleanuninstallappsql.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

typedef QMap<QString, QString> StringMap;

class TestAppSql : public TrashCleanUninstallAppSql
{
public:
    explicit TestAppSql(const QString &path)
        : m_path(path)
    {
    }

    QString getDBPath() override { return m_path; }

private:
    QString m_path;
};

class TestSqlBinding : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;

    // app id -> app name
    static StringMap records(TrashCleanUninstallAppSql &sql)
    {
        StringMap result;
        QObject context;
        connect(&sql,
                &TrashCleanUninstallAppSql::sendQueryResultSignal,
                &context,
                [&](const QVariantList &rows) {
                    for (const QVariant &row : rows) {
                        result.insert(row.toStringList().value(0), row.toStringList().value(1));
                    }
                });
        sql.executeCmd(TrashCleanUninstallAppSql::GET_ALL_RECORDS);
        return result;
    }

private Q_SLOTS:
    void initTestCase() { QVERIFY(m_dir.isValid()); }

    void appRecordsKeepTextAsIs_data()
    {
        QTest::addColumn<QString>("id");
        QTest::addColumn<QString>("name");
        QTest::newRow("plain") << "firefox" << "Firefox";
        QTest::newRow("quote") << "o'hara" << "O'Hara's app";
        QTest::newRow("sql") << "x'); drop table uninstallAppinfo; --" << "' or '1'='1";
        QTest::newRow("place markers") << "%1 %2" << "? :name %1";
        QTest::newRow("empty name") << "noname" << "";
        QTest::newRow("null name") << "noname" << QString();
        QTest::newRow("unicode") << "电脑管家" << "Gestión ñ";
    }

    void appRecordsKeepTextAsIs()
    {
        QFETCH(QString, id);
        QFETCH(QString, name);
        TestAppSql sql(m_dir.filePath(QString("apps-%1.db").arg(QTest::currentDataTag())));
        QVERIFY(sql.init());
        sql.executeCmd(TrashCleanUninstallAppSql::INSERT_A_RECORD, { "other", "Other" });
        sql.executeCmd(TrashCleanUninstallAppSql::INSERT_A_RECORD, { id, name });
        QCOMPARE(records(sql), (StringMap{ { "other", "Other" }, { id, name } }));

        sql.executeCmd(TrashCleanUninstallAppSql::DELETE_A_RECORD, { id });
        QCOMPARE(records(sql), (StringMap{ { "other", "Other" } }));
    }

    void deleteOnlyMatchesTheWholeId()
    {
        TestAppSql sql(m_dir.filePath("delete.db"));
        QVERIFY(sql.init());
        sql.executeCmd(TrashCleanUninstallAppSql::INSERT_A_RECORD, { "a", "A" });
        sql.executeCmd(TrashCleanUninstallAppSql::DELETE_A_RECORD, { "x' or '1'='1" });
        QCOMPARE(records(sql).size(), 1);
    }

    void repeatedAppIsRecordedOnce()
    {
        TestAppSql sql(m_dir.filePath("repeated.db"));
        QVERIFY(sql.init());
        int rows = 0;
        connect(&sql, &TrashCleanUninstallAppSql::sendQueryResultSignal, this, [&](const QVariantList &r) {
            rows = r.size();
        });
        sql.executeCmd(TrashCleanUninstallAppSql::INSERT_A_RECORD, { "a", "A" });
        sql.executeCmd(TrashCleanUninstallAppSql::INSERT_A_RECORD, { "a", "A" });
        sql.executeCmd(TrashCleanUninstallAppSql::INSERT_A_RECORD, { "b", "A" });
        sql.executeCmd(TrashCleanUninstallAppSql::GET_ALL_RECORDS);
        QCOMPARE(rows, 2);
    }

    void wrongParametersAreIgnored()
    {
        TestAppSql sql(m_dir.filePath("params.db"));
        QVERIFY(sql.init());
        sql.executeCmd(TrashCleanUninstallAppSql::INSERT_A_RECORD, { "a" });
        sql.executeCmd(TrashCleanUninstallAppSql::INSERT_A_RECORD, { "", "A" });
        QVERIFY(records(sql).isEmpty());
    }

    void packageFilesKeepTextAsIs()
    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "packages");
        db.setDatabaseName(m_dir.filePath("packages.db"));
        QVERIFY(db.open());
        QSqlQuery query(db);
        QVERIFY(query.exec("create table package_binary_file (binaryPath, packageName)"));

        const StringMap files{ { "/usr/share/it's %1.txt", "one" },
                               { "/usr/bin/plain", "one" },
                               { "/usr/bin/two", "t'wo" } };
        SecurityPkgNameSql sql(db);
        sql.insertPackageLinkInfo(files);
        QCOMPARE(packageFiles(query), files);

        sql.deletePackageLinkInfo("x' or '1'='1");
        QCOMPARE(packageFiles(query), files);
        sql.deletePackageLinkInfo("t'wo");
        QCOMPARE(packageFiles(query).size(), 2);
    }

    void connectionsAreRemoved()
    {
        const QStringList before = QSqlDatabase::connectionNames();
        for (int i = 0; i < 3; ++i) {
            TestAppSql sql(m_dir.filePath("connections.db"));
            QVERIFY(sql.init());
            QCOMPARE(QSqlDatabase::connectionNames().size(), before.size() + 1);
        }
        {
            TestAppSql sql(m_dir.filePath("missing/connections.db"));
            QVERIFY(!sql.init());
        }
        QCOMPARE(QSqlDatabase::connectionNames().size(), before.size());
    }

    void onlyApplicationFilesAreRecorded()
    {
        // a fake dpkg that rejects anything but "-L demo"
        QDir(m_dir.path()).mkdir("bin");
        QFile dpkg(m_dir.filePath("bin/dpkg"));
        QVERIFY(dpkg.open(QFile::WriteOnly));
        dpkg.write("#!/bin/sh\n"
                   "case \"$1\" in\n"
                   "--search) echo 'demo: /usr/share/applications/demo.desktop';;\n"
                   "-L) [ \"$#$2\" = 2demo ] || exit 1\n"
                   "printf '%s\\n' /. /usr /usr/bin /usr/bin/demo /etc/demo.rules"
                   " /usr/share/doc /usr/share/demo/a.txt /usr/share/demo/a.png /usr/lib/usr/bin/x"
                   " /opt/apps/demo/run;;\n"
                   "esac\n");
        dpkg.close();
        QVERIFY(dpkg.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));

        const QByteArray path = qgetenv("PATH");
        qputenv("PATH", QFile::encodeName(m_dir.filePath("bin")) + ":" + path);
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "dpkg");
        db.setDatabaseName(m_dir.filePath("dpkg.db"));
        // rows of an old version, they are replaced even if the package is already known
        QVERIFY(db.open());
        QVERIFY(QSqlQuery(db).exec("create table package_binary_file (binaryPath, packageName)"));
        SecurityPkgNameSql sql(db);
        sql.insertPackageLinkInfo({ { "/.", "demo" }, { "/usr/share/doc", "demo" } });
        sql.createPackageLinkTable();
        // nothing to rebuild the second time
        sql.createPackageLinkTable();
        qputenv("PATH", path);

        QSqlQuery query(db);
        QCOMPARE(packageFiles(query),
                 (StringMap{ { "/usr/bin/demo", "demo" },
                             { "/usr/share/demo/a.txt", "demo" },
                             { "/opt/apps/demo/run", "demo" } }));
    }

private:
    static StringMap packageFiles(QSqlQuery &query)
    {
        StringMap result;
        query.exec("select binaryPath, packageName from package_binary_file");
        while (query.next()) {
            result.insert(query.value(0).toString(), query.value(1).toString());
        }
        return result;
    }
};

QTEST_GUILESS_MAIN(TestSqlBinding)

#include "tst_sqlbinding.moc"

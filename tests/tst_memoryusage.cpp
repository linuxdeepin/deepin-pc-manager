// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "memoryusage.h"

#include <QTemporaryFile>
#include <QtTest>

class TestMemoryUsage : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void percent_data()
    {
        QTest::addColumn<QByteArray>("meminfo");
        QTest::addColumn<int>("expected");
        QTest::newRow("cache counts as available")
            << QByteArray("MemTotal:       1000 kB\nMemFree:  50 kB\nMemAvailable:   600 kB\n"
                          "Cached:  500 kB\n")
            << 40;
        QTest::newRow("rounded") << QByteArray("MemTotal: 1000 kB\nMemAvailable: 344 kB\n") << 66;
        QTest::newRow("all free") << QByteArray("MemTotal: 10 kB\nMemAvailable: 10 kB\n") << 0;
        QTest::newRow("full") << QByteArray("MemTotal: 10 kB\nMemAvailable: 0 kB\n") << 100;
        QTest::newRow("empty") << QByteArray() << -1;
        QTest::newRow("no available") << QByteArray("MemTotal: 1000 kB\n") << -1;
        QTest::newRow("no total") << QByteArray("MemAvailable: 1000 kB\n") << -1;
        QTest::newRow("zero total") << QByteArray("MemTotal: 0 kB\nMemAvailable: 0 kB\n") << -1;
        QTest::newRow("not a number") << QByteArray("MemTotal: x kB\nMemAvailable: 1 kB\n") << -1;
    }

    void percent()
    {
        QFETCH(QByteArray, meminfo);
        QFETCH(int, expected);
        QTemporaryFile file;
        QVERIFY(file.open());
        file.write(meminfo);
        file.close();
        QCOMPARE(usedMemoryPercent(file.fileName()), expected);
    }

    void unknownWithoutFile() { QCOMPARE(usedMemoryPercent("/no/such/file"), -1); }

    void readsThisSystem()
    {
        const int percent = usedMemoryPercent();
        QVERIFY(percent >= 0 && percent <= 100);
    }
};

QTEST_GUILESS_MAIN(TestMemoryUsage)

#include "tst_memoryusage.moc"

// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "backgroundtask.h"

#include <QThread>
#include <QTimer>
#include <QtTest>

class TestBackgroundTask : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // the task may end before the event loop starts, the notification must not be lost
    void instantTasksNeverHang()
    {
        for (int i = 0; i < 5000; ++i) {
            QCOMPARE(waitInBackground([i] { return i; }), i);
        }
    }

    void eventsAreProcessedWhileWaiting()
    {
        int ticks = 0;
        QTimer timer;
        connect(&timer, &QTimer::timeout, this, [&ticks] { ++ticks; });
        timer.start(5);
        QThread *worker = waitInBackground([] {
            QThread::msleep(200);
            return QThread::currentThread();
        });
        QVERIFY(worker != QThread::currentThread());
        QVERIFY(ticks > 2);
    }

    void nestedCallsKeepTheirOwnResults()
    {
        QString inner;
        QTimer::singleShot(10, this, [&inner] {
            inner = waitInBackground([] { return QString("inner"); });
        });
        const QString outer = waitInBackground([] {
            QThread::msleep(100);
            return QString("outer");
        });
        QCOMPARE(outer, QString("outer"));
        QCOMPARE(inner, QString("inner"));
    }

    // data captured by reference must outlive the task when the application quits
    void quitWaitsForTheTask()
    {
        bool done = false;
        QTimer::singleShot(10, qApp, &QCoreApplication::quit);
        const int result = waitInBackground([&done] {
            QThread::msleep(200);
            done = true;
            return 7;
        });
        QVERIFY(done);
        QCOMPARE(result, 7);
    }
};

QTEST_GUILESS_MAIN(TestBackgroundTask)

#include "tst_backgroundtask.moc"

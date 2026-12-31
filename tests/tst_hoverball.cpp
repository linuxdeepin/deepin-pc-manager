// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "hoverballsprogress.h"

#include <QtTest>

DWIDGET_USE_NAMESPACE

class PaintCounter : public QObject
{
public:
    int count = 0;

    bool eventFilter(QObject *, QEvent *event) override
    {
        count += event->type() == QEvent::Paint;
        return false;
    }
};

class TestHoverBall : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void onlyRepaintsWhenNeeded()
    {
        HoverBallsProgress ball;
        PaintCounter paints;
        ball.installEventFilter(&paints);
        ball.setValue(40);
        ball.show();
        QVERIFY(QTest::qWaitForWindowExposed(&ball));
        QTest::qWait(100);

        paints.count = 0;
        QTest::qWait(300);
        QCOMPARE(paints.count, 0);

        ball.setValue(40);
        QTest::qWait(50);
        QCOMPARE(paints.count, 0);
        ball.setValue(41);
        QTRY_COMPARE(paints.count, 1);

        QEvent enter(QEvent::Enter);
        QCoreApplication::sendEvent(&ball, &enter);
        QTRY_VERIFY(paints.count > 4);

        QEvent leave(QEvent::Leave);
        QCoreApplication::sendEvent(&ball, &leave);
        QTest::qWait(50);
        paints.count = 0;
        QTest::qWait(300);
        QCOMPARE(paints.count, 0);
    }
};

QTEST_MAIN(TestHoverBall)
#include "tst_hoverball.moc"

// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

// Must run on a private bus: dbus-run-session -- tst_callerauthority

#include "callerauthority.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVirtualObject>
#include <QMutex>
#include <QThread>
#include <QtTest>

#include <unistd.h>

#define POLKIT_SERVICE "org.freedesktop.PolicyKit1"
#define POLKIT_PATH "/org/freedesktop/PolicyKit1/Authority"

typedef QMap<QString, QString> StringMap;
Q_DECLARE_METATYPE(StringMap)

// (bba{ss})
struct PolkitResult
{
    bool authorized = false;
    bool challenge = false;
    StringMap details;
};
Q_DECLARE_METATYPE(PolkitResult)

QDBusArgument &operator<<(QDBusArgument &arg, const PolkitResult &result)
{
    arg.beginStructure();
    arg << result.authorized << result.challenge << result.details;
    arg.endStructure();
    return arg;
}

const QDBusArgument &operator>>(const QDBusArgument &arg, PolkitResult &result)
{
    arg.beginStructure();
    arg >> result.authorized >> result.challenge >> result.details;
    arg.endStructure();
    return arg;
}

class FakePolkit : public QDBusVirtualObject
{
public:
    enum Mode { Answer, Fail, BadReply };

    QMutex mutex;
    Mode mode = Answer;
    QStringList allowed; // actions allowed at once
    QStringList withPassword; // actions allowed when the user can be asked
    QString signature;
    QString kind;
    QString name;

    QString introspect(const QString &) const override { return QString(); }

    bool handleMessage(const QDBusMessage &msg, const QDBusConnection &bus) override
    {
        QMutexLocker lock(&mutex);
        if (msg.member() != "CheckAuthorization") {
            return false;
        }
        signature = msg.signature();
        const QDBusArgument arg = msg.arguments().value(0).value<QDBusArgument>();
        QVariantMap details;
        arg.beginStructure();
        arg >> kind >> details;
        arg.endStructure();
        name = details.value("name").toString();

        if (mode == Fail) {
            return bus.send(msg.createErrorReply(POLKIT_SERVICE ".Error.Failed", "failed"));
        }
        if (mode == BadReply) {
            return bus.send(msg.createReply(true));
        }
        const QString action = msg.arguments().value(1).toString();
        const bool interactive = msg.arguments().value(3).toUInt() & 1;
        PolkitResult result;
        result.authorized =
            allowed.contains(action) || (interactive && withPassword.contains(action));
        result.challenge = !result.authorized && withPassword.contains(action);
        return bus.send(msg.createReply(QVariant::fromValue(result)));
    }
};

class TestCallerAuthority : public QObject
{
    Q_OBJECT

private:
    QThread m_thread;
    FakePolkit *m_polkit = nullptr;
    QDBusConnection m_bus = QDBusConnection("unset");

    static bool ask(const QString &busName, const QString &action)
    {
        QObject context;
        int calls = 0;
        bool answer = false;
        CallerAuthority::authorize(busName, action, &context, [&](bool allowed) {
            ++calls;
            answer = allowed;
        });
        [&] { QTRY_COMPARE(calls, 1); }();
        return calls == 1 && answer;
    }

private Q_SLOTS:
    void initTestCase()
    {
        qDBusRegisterMetaType<StringMap>();
        qDBusRegisterMetaType<PolkitResult>();
        m_bus = QDBusConnection::connectToBus(QDBusConnection::SystemBus, "polkit");
        m_polkit = new FakePolkit;
        m_polkit->moveToThread(&m_thread);
        m_thread.start();
        QVERIFY(m_bus.registerVirtualObject(POLKIT_PATH, m_polkit));
    }

    void init()
    {
        m_polkit->mode = FakePolkit::Answer;
        m_polkit->allowed = QStringList{ AUTH_ACTION_USE };
        m_polkit->withPassword = QStringList{ AUTH_ACTION_CLEAN_LOGS };
        QVERIFY(m_bus.registerService(POLKIT_SERVICE));
    }

    void cleanup() { m_bus.unregisterService(POLKIT_SERVICE); }

    void cleanupTestCase()
    {
        m_bus.unregisterObject(POLKIT_PATH);
        m_thread.quit();
        m_thread.wait();
        delete m_polkit;
        m_bus = QDBusConnection("unset");
        QDBusConnection::disconnectFromBus("polkit");
    }

    void sendsTheBusNameOfTheCaller()
    {
        QVERIFY(CallerAuthority::isAuthorized(":1.42", AUTH_ACTION_USE));
        QCOMPARE(m_polkit->signature, QString("(sa{sv})sa{ss}us"));
        QCOMPARE(m_polkit->kind, QString("system-bus-name"));
        QCOMPARE(m_polkit->name, QString(":1.42"));
    }

    void onlyAsksTheUserWhenInteractive()
    {
        QVERIFY(!CallerAuthority::isAuthorized(":1.42", AUTH_ACTION_CLEAN_LOGS));
        QVERIFY(ask(":1.42", AUTH_ACTION_CLEAN_LOGS));
    }

    void deniesOtherActions()
    {
        QVERIFY(!CallerAuthority::isAuthorized(":1.42", "other"));
        QVERIFY(!ask(":1.42", "other"));
    }

    void deniesWithoutCaller()
    {
        QVERIFY(!CallerAuthority::isAuthorized(QString(), AUTH_ACTION_USE));
        QVERIFY(!ask(QString(), AUTH_ACTION_USE));
    }

    void deniesWhenPolkitFails_data()
    {
        QTest::addColumn<int>("mode");
        QTest::newRow("error") << int(FakePolkit::Fail);
        QTest::newRow("unexpected reply") << int(FakePolkit::BadReply);
    }

    void deniesWhenPolkitFails()
    {
        QFETCH(int, mode);
        m_polkit->mode = FakePolkit::Mode(mode);
        QVERIFY(!CallerAuthority::isAuthorized(":1.42", AUTH_ACTION_USE));
        QVERIFY(!ask(":1.42", AUTH_ACTION_USE));
    }

    void deniesWithoutPolkit()
    {
        m_bus.unregisterService(POLKIT_SERVICE);
        QVERIFY(!CallerAuthority::isAuthorized(":1.42", AUTH_ACTION_USE));
        QVERIFY(!ask(":1.42", AUTH_ACTION_USE));
    }

    void recognizesRoot()
    {
        QCOMPARE(CallerAuthority::isRoot(m_bus.baseService()), getuid() == 0);
        QVERIFY(!CallerAuthority::isRoot(":9.99"));
    }
};

int main(int argc, char *argv[])
{
    qputenv("DBUS_SYSTEM_BUS_ADDRESS", qgetenv("DBUS_SESSION_BUS_ADDRESS"));
    QCoreApplication app(argc, argv);
    TestCallerAuthority test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_callerauthority.moc"

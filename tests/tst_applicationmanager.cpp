// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

// Must run on a private bus: dbus-run-session -- tst_applicationmanager

#include "applicationmanager.h"
#include "window/modules/common/ddedbusnames.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QLocale>
#include <QMutex>
#include <QThread>
#include <QtTest>

typedef QMap<QString, QString> StringMap;
typedef QMap<QString, QVariantMap> InterfaceMap;
typedef QMap<QDBusObjectPath, InterfaceMap> ManagedObjects;
Q_DECLARE_METATYPE(StringMap)
Q_DECLARE_METATYPE(InterfaceMap)
Q_DECLARE_METATYPE(ManagedObjects)

// Minimal org.desktopspec.ApplicationManager1
class FakeAppManager : public QDBusVirtualObject
{
public:
    QMutex mutex;
    QMap<QString, QVariantMap> apps; // object path -> properties
    QString launched;

    QString introspect(const QString &) const override { return QString(); }

    bool handleMessage(const QDBusMessage &msg, const QDBusConnection &bus) override
    {
        QMutexLocker lock(&mutex);
        if (msg.path() == APP_MANAGER_PATH
            && msg.interface() == APP_MANAGER_OBJECT_MANAGER_INTERFACE
            && msg.member() == "GetManagedObjects") {
            ManagedObjects objects;
            for (auto it = apps.cbegin(); it != apps.cend(); ++it) {
                objects[QDBusObjectPath(it.key())][APP_MANAGER_APP_INTERFACE] = it.value();
            }
            return bus.send(msg.createReply(QVariant::fromValue(objects)));
        }
        if (!apps.contains(msg.path())) {
            return false;
        }
        if (msg.interface() == APP_MANAGER_APP_INTERFACE && msg.member() == "Launch") {
            launched = msg.path();
            return bus.send(msg.createReply());
        }

        const QString property = msg.arguments().value(1).toString();
        if (msg.interface() != "org.freedesktop.DBus.Properties"
            || msg.arguments().value(0).toString() != APP_MANAGER_APP_INTERFACE
            || !apps[msg.path()].contains(property)) {
            return false;
        }
        if (msg.member() == "Get") {
            return bus.send(msg.createReply(
                QVariant::fromValue(QDBusVariant(apps[msg.path()].value(property)))));
        }
        if (msg.member() == "Set") {
            apps[msg.path()][property] =
                msg.arguments().value(2).value<QDBusVariant>().variant();
            return bus.send(msg.createReply());
        }
        return false;
    }

    void add(const QString &object, const QString &desktop, const StringMap &names, bool noDisplay)
    {
        QVariantMap props;
        props["ID"] = QFileInfo(desktop).completeBaseName();
        props["DesktopSourcePath"] = desktop;
        props["Name"] = QVariant::fromValue(names);
        props["Icons"] = QVariant::fromValue(StringMap{ { "Desktop Entry", "icon-" + object } });
        props["NoDisplay"] = noDisplay;
        props["AutoStart"] = false;
        apps[QString(APP_MANAGER_PATH) + "/" + object] = props;
    }
};

class TestApplicationManager : public QObject
{
    Q_OBJECT

private:
    QThread m_thread;
    FakeAppManager m_fake;
    const QString m_firefox = "/usr/share/applications/firefox.desktop";

    static QDBusConnection serverBus()
    {
        return QDBusConnection::connectToBus(QDBusConnection::SessionBus, "server");
    }

private Q_SLOTS:
    void initTestCase()
    {
        qDBusRegisterMetaType<StringMap>();
        qDBusRegisterMetaType<InterfaceMap>();
        qDBusRegisterMetaType<ManagedObjects>();
        QLocale::setDefault(QLocale("es_ES"));

        m_fake.add("firefox", m_firefox, { { "default", "Web" }, { "es", "Navegador" } }, false);
        m_fake.add("hidden", "/usr/share/applications/hidden.desktop", {}, true);
        m_fake.moveToThread(&m_thread);
        m_thread.start();
    }

    void cleanupTestCase()
    {
        m_thread.quit();
        m_thread.wait();
    }

    void unavailableIsNotEmpty()
    {
        QList<InstalledAppInfo> apps;
        QVERIFY(!ApplicationManager().listApps(apps));
        QVERIFY(!ApplicationManager().setAutoStart(m_firefox, true));

        QDBusConnection bus = serverBus();
        QVERIFY(bus.registerVirtualObject(APP_MANAGER_PATH, &m_fake, QDBusConnection::SubPath));
        QVERIFY(bus.registerService(APP_MANAGER_SERVICE));
        QVERIFY(ApplicationManager().listApps(apps));
    }

    void list()
    {
        QList<InstalledAppInfo> apps;
        QVERIFY(ApplicationManager().listApps(apps));
        QCOMPARE(apps.size(), 2);
        QCOMPARE(apps[0].id, QString("firefox"));
        QCOMPARE(apps[0].desktopPath, m_firefox);
        QCOMPARE(apps[0].name, QString("Navegador"));
        QCOMPARE(apps[0].icon, QString("icon-firefox"));
        QVERIFY(!apps[0].noDisplay);
        QCOMPARE(apps[1].name, QString("hidden"));
        QVERIFY(apps[1].noDisplay);
    }

    void autoStart()
    {
        ApplicationManager manager;
        QVERIFY(!manager.isAutoStart(m_firefox));
        QVERIFY(manager.setAutoStart(m_firefox, true));
        QVERIFY(manager.isAutoStart(m_firefox));
        QVERIFY(manager.setAutoStart(m_firefox, false));
        QVERIFY(!manager.isAutoStart(m_firefox));
        QVERIFY(!manager.setAutoStart("/unknown.desktop", true));
    }

    void appExportedAgain()
    {
        const QString oldPath = QString(APP_MANAGER_PATH) + "/firefox";
        const QString newPath = QString(APP_MANAGER_PATH) + "/firefox2";
        const auto move = [this](const QString &from, const QString &to) {
            QMutexLocker lock(&m_fake.mutex);
            m_fake.apps[to] = m_fake.apps.take(from);
        };

        ApplicationManager manager;
        QVERIFY(manager.setAutoStart(m_firefox, true));
        move(oldPath, newPath);
        QVERIFY(manager.isAutoStart(m_firefox));
        move(newPath, oldPath);
        QVERIFY(manager.setAutoStart(m_firefox, false));
        move(oldPath, newPath);
        QVERIFY(manager.launch(m_firefox));
        QTRY_VERIFY([this] {
            QMutexLocker lock(&m_fake.mutex);
            return m_fake.launched.endsWith("/firefox2");
        }());
        move(newPath, oldPath);
    }

    void launch()
    {
        QVERIFY(ApplicationManager().launch(m_firefox));
        QTRY_VERIFY([this] {
            QMutexLocker lock(&m_fake.mutex);
            return m_fake.launched.endsWith("/firefox");
        }());
        QVERIFY(!ApplicationManager().launch("/unknown.desktop"));
    }
};

QTEST_GUILESS_MAIN(TestApplicationManager)
#include "tst_applicationmanager.moc"

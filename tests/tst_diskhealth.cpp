// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

// Must run on a private bus: dbus-run-session -- tst_diskhealth

#include "diskhealth.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusVirtualObject>
#include <QMutex>
#include <QThread>
#include <QtTest>

#define UDISKS_SERVICE "org.freedesktop.UDisks2"
#define UDISKS_PATH "/org/freedesktop/UDisks2"

typedef QMap<QString, QVariantMap> InterfaceMap;
typedef QMap<QDBusObjectPath, InterfaceMap> ManagedObjects;
Q_DECLARE_METATYPE(InterfaceMap)
Q_DECLARE_METATYPE(ManagedObjects)
Q_DECLARE_METATYPE(QList<InterfaceMap>)

class FakeUDisks : public QDBusVirtualObject
{
public:
    QMutex mutex;
    QList<InterfaceMap> drives;

    QString introspect(const QString &) const override { return QString(); }

    bool handleMessage(const QDBusMessage &msg, const QDBusConnection &bus) override
    {
        QMutexLocker lock(&mutex);
        if (msg.path() != UDISKS_PATH || msg.interface() != "org.freedesktop.DBus.ObjectManager"
            || msg.member() != "GetManagedObjects") {
            return false;
        }
        ManagedObjects objects;
        objects[QDBusObjectPath(UDISKS_PATH "/Manager")]["org.freedesktop.UDisks2.Manager"] = {
            { "Version", "2.10" }
        };
        for (int i = 0; i < drives.size(); ++i) {
            objects[QDBusObjectPath(QString(UDISKS_PATH "/drives/d%1").arg(i))] = drives.at(i);
        }
        return bus.send(msg.createReply(QVariant::fromValue(objects)));
    }
};

static InterfaceMap ata(bool failing, qulonglong updated = 1, bool enabled = true, bool supported = true)
{
    return { { "org.freedesktop.UDisks2.Drive", {} },
             { "org.freedesktop.UDisks2.Drive.Ata",
               { { "SmartSupported", supported },
                 { "SmartEnabled", enabled },
                 { "SmartUpdated", updated },
                 { "SmartFailing", failing } } } };
}

static InterfaceMap nvme(const QStringList &warnings, qulonglong updated = 1)
{
    return { { "org.freedesktop.UDisks2.Drive", {} },
             { "org.freedesktop.UDisks2.NVMe.Controller",
               { { "SmartUpdated", updated }, { "SmartCriticalWarning", warnings } } } };
}

class TestDiskHealth : public QObject
{
    Q_OBJECT

private:
    QThread m_thread;
    FakeUDisks *m_udisks = nullptr;
    QDBusConnection m_bus = QDBusConnection("unset");

private Q_SLOTS:
    void initTestCase()
    {
        qDBusRegisterMetaType<InterfaceMap>();
        qDBusRegisterMetaType<ManagedObjects>();
        m_bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "udisks");
        m_udisks = new FakeUDisks;
        m_udisks->moveToThread(&m_thread);
        m_thread.start();
        QVERIFY(m_bus.registerVirtualObject(UDISKS_PATH, m_udisks, QDBusConnection::SubPath));
        QVERIFY(m_bus.registerService(UDISKS_SERVICE));
    }

    void cleanupTestCase()
    {
        m_bus.unregisterObject(UDISKS_PATH);
        m_thread.quit();
        m_thread.wait();
        delete m_udisks;
        m_bus = QDBusConnection("unset");
        QDBusConnection::disconnectFromBus("udisks");
    }

    void state_data()
    {
        QTest::addColumn<QList<InterfaceMap>>("drives");
        QTest::addColumn<int>("expected");
        const InterfaceMap usbStick{ { "org.freedesktop.UDisks2.Drive", {} } };
        typedef QList<InterfaceMap> Drives;

        QTest::newRow("no disks") << Drives{} << int(DiskHealth::Unknown);
        QTest::newRow("no smart") << Drives{ usbStick } << int(DiskHealth::Unknown);
        QTest::newRow("ata unsupported")
            << Drives{ ata(false, 0, false, false) } << int(DiskHealth::Unknown);
        QTest::newRow("ata disabled") << Drives{ ata(false, 1, false) } << int(DiskHealth::Unknown);
        QTest::newRow("ata never read") << Drives{ ata(false, 0) } << int(DiskHealth::Unknown);
        QTest::newRow("ata healthy") << Drives{ ata(false) } << int(DiskHealth::Healthy);
        QTest::newRow("ata failing") << Drives{ ata(true) } << int(DiskHealth::Failing);
        QTest::newRow("nvme never read") << Drives{ nvme({}, 0) } << int(DiskHealth::Unknown);
        QTest::newRow("nvme healthy") << Drives{ nvme({}) } << int(DiskHealth::Healthy);
        QTest::newRow("nvme failing") << Drives{ nvme({ "degraded" }) } << int(DiskHealth::Failing);
        QTest::newRow("healthy and unknown")
            << Drives{ usbStick, ata(false) } << int(DiskHealth::Healthy);
        QTest::newRow("one failing among healthy")
            << Drives{ ata(false), nvme({ "spare" }), ata(false) } << int(DiskHealth::Failing);
    }

    void state()
    {
        QFETCH(QList<InterfaceMap>, drives);
        QFETCH(int, expected);
        {
            QMutexLocker lock(&m_udisks->mutex);
            m_udisks->drives = drives;
        }
        QCOMPARE(int(DiskHealth::check(QDBusConnection::sessionBus())), expected);
    }

    void unknownWithoutService()
    {
        QVERIFY(m_bus.unregisterService(UDISKS_SERVICE));
        QCOMPARE(int(DiskHealth::check(QDBusConnection::sessionBus())), int(DiskHealth::Unknown));
    }
};

QTEST_GUILESS_MAIN(TestDiskHealth)

#include "tst_diskhealth.moc"

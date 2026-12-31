// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "diskhealth.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDebug>
#include <QVariantMap>

#define UDISKS_SERVICE "org.freedesktop.UDisks2"
#define UDISKS_PATH "/org/freedesktop/UDisks2"
#define UDISKS_ATA_INTERFACE "org.freedesktop.UDisks2.Drive.Ata"
#define UDISKS_NVME_INTERFACE "org.freedesktop.UDisks2.NVMe.Controller"
// the caller waits in the GUI thread
#define UDISKS_TIMEOUT_MS 3000

namespace {

DiskHealth::State ataState(const QVariantMap &props)
{
    // SmartFailing is false too when SMART is unavailable or was never read
    if (!props.value("SmartSupported").toBool() || !props.value("SmartEnabled").toBool()
        || props.value("SmartUpdated").toULongLong() == 0) {
        return DiskHealth::Unknown;
    }
    return props.value("SmartFailing").toBool() ? DiskHealth::Failing : DiskHealth::Healthy;
}

DiskHealth::State nvmeState(const QVariantMap &props)
{
    if (props.value("SmartUpdated").toULongLong() == 0) {
        return DiskHealth::Unknown;
    }
    return props.value("SmartCriticalWarning").toStringList().isEmpty() ? DiskHealth::Healthy
                                                                        : DiskHealth::Failing;
}

} // namespace

namespace DiskHealth {

State check(const QDBusConnection &connection)
{
    const QDBusMessage reply =
        connection.call(QDBusMessage::createMethodCall(UDISKS_SERVICE,
                                                       UDISKS_PATH,
                                                       "org.freedesktop.DBus.ObjectManager",
                                                       "GetManagedObjects"),
                        QDBus::Block,
                        UDISKS_TIMEOUT_MS);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.signature() != "a{oa{sa{sv}}}") {
        qWarning() << "[DiskHealth] can not read the disks :" << reply.errorMessage();
        return Unknown;
    }

    State result = Unknown;
    const QDBusArgument arg = reply.arguments().first().value<QDBusArgument>();
    arg.beginMap();
    while (!arg.atEnd()) {
        QDBusObjectPath path;
        QMap<QString, QVariantMap> interfaces;
        arg.beginMapEntry();
        arg >> path >> interfaces;
        arg.endMapEntry();

        State state = Unknown;
        if (interfaces.contains(UDISKS_ATA_INTERFACE)) {
            state = ataState(interfaces.value(UDISKS_ATA_INTERFACE));
        } else if (interfaces.contains(UDISKS_NVME_INTERFACE)) {
            state = nvmeState(interfaces.value(UDISKS_NVME_INTERFACE));
        }
        if (state == Failing) {
            qWarning() << "[DiskHealth] failing disk :" << path.path();
        }
        result = qMax(result, state);
    }
    arg.endMap();
    return result;
}

} // namespace DiskHealth

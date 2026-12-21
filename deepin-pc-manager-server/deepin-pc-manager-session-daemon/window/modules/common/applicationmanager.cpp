// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "applicationmanager.h"

#include "../../deepin-pc-manager/src/window/modules/common/ddedbusnames.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QDebug>
#include <QLocale>
#include <QVariantMap>

#define PROPERTIES_INTERFACE "org.freedesktop.DBus.Properties"
#define AUTO_START_PROPERTY "AutoStart"

typedef QMap<QString, QString> StringMap;

static QString localizedName(const StringMap &names, const QString &fallback)
{
    const QString locale = QLocale().name();
    for (const QString &key : { locale, locale.section('_', 0, 0), QString("default") }) {
        const QString name = names.value(key);
        if (!name.isEmpty()) {
            return name;
        }
    }
    return fallback;
}

ApplicationManager::ApplicationManager(const QDBusConnection &connection)
    : m_connection(connection)
{
}

bool ApplicationManager::listApps(QList<InstalledAppInfo> &apps)
{
    apps.clear();
    const QDBusMessage reply =
        m_connection.call(QDBusMessage::createMethodCall(APP_MANAGER_SERVICE,
                                                         APP_MANAGER_PATH,
                                                         APP_MANAGER_OBJECT_MANAGER_INTERFACE,
                                                         "GetManagedObjects"));
    if (reply.type() != QDBusMessage::ReplyMessage || reply.signature() != "a{oa{sa{sv}}}") {
        qWarning() << "[ApplicationManager] [listApps] failed :" << reply.errorMessage();
        return false;
    }

    m_objectPaths.clear();
    const QDBusArgument arg = reply.arguments().first().value<QDBusArgument>();
    arg.beginMap();
    while (!arg.atEnd()) {
        QDBusObjectPath path;
        QMap<QString, QVariantMap> interfaces;
        arg.beginMapEntry();
        arg >> path >> interfaces;
        arg.endMapEntry();

        const QVariantMap props = interfaces.value(APP_MANAGER_APP_INTERFACE);
        InstalledAppInfo app;
        app.id = props.value("ID").toString();
        app.desktopPath = props.value("DesktopSourcePath").toString();
        if (app.id.isEmpty() || app.desktopPath.isEmpty()) {
            continue;
        }
        app.name = localizedName(qdbus_cast<StringMap>(props.value("Name")), app.id);
        app.icon = qdbus_cast<StringMap>(props.value("Icons")).value("Desktop Entry");
        app.noDisplay = props.value("NoDisplay").toBool();
        app.autoStart = props.value(AUTO_START_PROPERTY).toBool();
        apps.append(app);
        m_objectPaths.insert(app.desktopPath, path.path());
    }
    arg.endMap();
    return true;
}

bool ApplicationManager::isAutoStart(const QString &desktopPath)
{
    const QString path = objectPath(desktopPath);
    if (path.isEmpty()) {
        return false;
    }

    QDBusMessage msg =
        QDBusMessage::createMethodCall(APP_MANAGER_SERVICE, path, PROPERTIES_INTERFACE, "Get");
    msg << APP_MANAGER_APP_INTERFACE << AUTO_START_PROPERTY;
    const QDBusMessage reply = m_connection.call(msg);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        qWarning() << "[ApplicationManager] [isAutoStart] failed :" << reply.errorMessage();
        return false;
    }
    return reply.arguments().first().value<QDBusVariant>().variant().toBool();
}

bool ApplicationManager::setAutoStart(const QString &desktopPath, bool enable)
{
    const QString path = objectPath(desktopPath);
    if (path.isEmpty()) {
        return false;
    }

    QDBusMessage msg =
        QDBusMessage::createMethodCall(APP_MANAGER_SERVICE, path, PROPERTIES_INTERFACE, "Set");
    msg << APP_MANAGER_APP_INTERFACE << AUTO_START_PROPERTY
        << QVariant::fromValue(QDBusVariant(enable));
    const QDBusMessage reply = m_connection.call(msg);
    if (reply.type() != QDBusMessage::ReplyMessage) {
        qWarning() << "[ApplicationManager] [setAutoStart] failed :" << reply.errorMessage();
        return false;
    }
    return true;
}

bool ApplicationManager::launch(const QString &desktopPath)
{
    const QString path = objectPath(desktopPath);
    if (path.isEmpty()) {
        return false;
    }

    QDBusMessage msg =
        QDBusMessage::createMethodCall(APP_MANAGER_SERVICE, path, APP_MANAGER_APP_INTERFACE, "Launch");
    msg << QString() << QStringList() << QVariantMap();
    return m_connection.send(msg);
}

QString ApplicationManager::objectPath(const QString &desktopPath)
{
    if (!m_objectPaths.contains(desktopPath)) {
        QList<InstalledAppInfo> apps;
        listApps(apps);
    }
    return m_objectPaths.value(desktopPath);
}

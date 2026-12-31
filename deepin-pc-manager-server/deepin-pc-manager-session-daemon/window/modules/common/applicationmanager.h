// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APPLICATIONMANAGER_H
#define APPLICATIONMANAGER_H

#include <QDBusConnection>
#include <QDBusMessage>
#include <QList>
#include <QMap>
#include <QString>

struct InstalledAppInfo {
    QString id; // desktop file name without suffix
    QString desktopPath;
    QString name; // localized
    QString icon;
    bool noDisplay = false;
    bool autoStart = false;
};

// Client of org.desktopspec.ApplicationManager1, which replaced the application list of
// com.deepin.dde.daemon.Launcher and the autostart methods of com.deepin.StartManager
class ApplicationManager
{
public:
    explicit ApplicationManager(
        const QDBusConnection &connection = QDBusConnection::sessionBus());

    // Every desktop entry known to the service, hidden ones included.
    // Returns false when the list is not available, which is not the same as empty
    bool listApps(QList<InstalledAppInfo> &apps);

    // Applications are identified by the path of their desktop file
    bool isAutoStart(const QString &desktopPath);
    bool setAutoStart(const QString &desktopPath, bool enable);
    bool launch(const QString &desktopPath);

private:
    // Get or Set of org.freedesktop.DBus.Properties. Not a reply when the app is unknown
    QDBusMessage callProperties(const QString &desktopPath,
                                const QString &method,
                                const QVariantList &arguments);
    QString objectPath(const QString &desktopPath);

    QDBusConnection m_connection;
    QMap<QString, QString> m_objectPaths; // desktop file -> object path
};

#endif // APPLICATIONMANAGER_H

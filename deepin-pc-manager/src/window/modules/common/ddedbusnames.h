// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DDEDBUSNAMES_H
#define DDEDBUSNAMES_H

// DBus names of the desktop services, as of deepin 23 and later

// Package manager (system bus)
#define LASTORE_SERVICE "org.deepin.dde.Lastore1"
#define LASTORE_PATH "/org/deepin/dde/Lastore1"
#define LASTORE_MANAGER_INTERFACE "org.deepin.dde.Lastore1.Manager"
#define LASTORE_UPDATER_INTERFACE "org.deepin.dde.Lastore1.Updater"
#define LASTORE_JOB_INTERFACE "org.deepin.dde.Lastore1.Job"

// Control center (session bus)
#define CONTROL_CENTER_SERVICE "org.deepin.dde.ControlCenter1"
#define CONTROL_CENTER_PATH "/org/deepin/dde/ControlCenter1"
#define CONTROL_CENTER_INTERFACE "org.deepin.dde.ControlCenter1"

// Network (session bus: vpn and proxy settings of the user)
#define NETWORK_SERVICE "org.deepin.dde.Network1"
#define NETWORK_PATH "/org/deepin/dde/Network1"
#define NETWORK_INTERFACE "org.deepin.dde.Network1"

// Installed applications and autostart (session bus)
#define APP_MANAGER_SERVICE "org.desktopspec.ApplicationManager1"
#define APP_MANAGER_PATH "/org/desktopspec/ApplicationManager1"
#define APP_MANAGER_APP_INTERFACE "org.desktopspec.ApplicationManager1.Application"
#define APP_MANAGER_OBJECT_MANAGER_INTERFACE "org.desktopspec.DBus.ObjectManager"

#endif // DDEDBUSNAMES_H

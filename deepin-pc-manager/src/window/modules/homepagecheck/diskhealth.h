// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DISKHEALTH_H
#define DISKHEALTH_H

#include <QDBusConnection>

// Health of the disks according to their own SMART self-assessment, as read by UDisks2
namespace DiskHealth {

enum State {
    Unknown, // no disk reported its health: not the same as healthy
    Healthy, // at least one disk reported its health, and none is failing
    Failing // at least one disk is failing
};

State check(const QDBusConnection &connection = QDBusConnection::systemBus());

} // namespace DiskHealth

#endif // DISKHEALTH_H

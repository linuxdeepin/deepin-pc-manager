// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CALLERAUTHORITY_H
#define CALLERAUTHORITY_H

#include <QString>

#include <functional>

class QObject;

// Actions declared in com.deepin.pc.manager.system.daemon.policy
#define AUTH_ACTION_USE "com.deepin.pc.manager.system.daemon.use"
#define AUTH_ACTION_CLEAN_PACKAGES "com.deepin.pc.manager.system.daemon.clean-packages"
#define AUTH_ACTION_CLEAN_LOGS "com.deepin.pc.manager.system.daemon.clean-logs"

// Asks polkit whether a caller of the root daemon may do something.
// The executable of the caller proves nothing: any user can run the real one with their own
// code preloaded. The caller is identified by its unique bus name, which can not be reused.
// Whatever goes wrong, the answer is "not authorized".
namespace CallerAuthority {

// Answers at once, the user is never asked for a password
bool isAuthorized(const QString &busName, const QString &action);

// May ask the user for a password. Does not block; done is called exactly once unless
// context is destroyed first
void authorize(const QString &busName,
               const QString &action,
               QObject *context,
               const std::function<void(bool)> &done);

// The caller runs as root
bool isRoot(const QString &busName);

} // namespace CallerAuthority

#endif // CALLERAUTHORITY_H

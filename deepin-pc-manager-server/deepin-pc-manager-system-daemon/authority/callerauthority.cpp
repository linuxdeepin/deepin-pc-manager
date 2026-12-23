// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "callerauthority.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDebug>
#include <QVariantMap>

#include <climits>

#define POLKIT_SERVICE "org.freedesktop.PolicyKit1"
#define POLKIT_PATH "/org/freedesktop/PolicyKit1/Authority"
#define POLKIT_INTERFACE "org.freedesktop.PolicyKit1.Authority"

typedef QMap<QString, QString> StringMap;
Q_DECLARE_METATYPE(StringMap)

// (sa{sv})
struct PolkitSubject
{
    QString kind;
    QVariantMap details;
};
Q_DECLARE_METATYPE(PolkitSubject)

QDBusArgument &operator<<(QDBusArgument &arg, const PolkitSubject &subject)
{
    arg.beginStructure();
    arg << subject.kind << subject.details;
    arg.endStructure();
    return arg;
}

const QDBusArgument &operator>>(const QDBusArgument &arg, PolkitSubject &subject)
{
    arg.beginStructure();
    arg >> subject.kind >> subject.details;
    arg.endStructure();
    return arg;
}

namespace {

enum CheckFlag { NoInteraction = 0, AllowUserInteraction = 1 };

// polkitd answers without the user, so it should never take this long
const int kCheckTimeoutMs = 5000;

QDBusMessage createCheck(const QString &busName, const QString &action, CheckFlag flag)
{
    qDBusRegisterMetaType<PolkitSubject>();
    qDBusRegisterMetaType<StringMap>();

    const PolkitSubject subject{ "system-bus-name", { { "name", busName } } };
    QDBusMessage msg = QDBusMessage::createMethodCall(POLKIT_SERVICE,
                                                      POLKIT_PATH,
                                                      POLKIT_INTERFACE,
                                                      "CheckAuthorization");
    msg << QVariant::fromValue(subject) << action << QVariant::fromValue(StringMap())
        << static_cast<uint>(flag) << QString();
    return msg;
}

bool readAnswer(const QDBusMessage &reply, const QString &busName, const QString &action)
{
    if (reply.type() != QDBusMessage::ReplyMessage || reply.signature() != "(bba{ss})") {
        qCritical() << "[CallerAuthority] can not check" << action << ":" << reply.errorMessage();
        return false;
    }

    bool isAuthorized = false;
    const QDBusArgument arg = reply.arguments().first().value<QDBusArgument>();
    arg.beginStructure();
    arg >> isAuthorized;
    // is_challenge and details are not needed
    if (!isAuthorized) {
        qWarning() << "[CallerAuthority]" << busName << "is not authorized for" << action;
    }
    return isAuthorized;
}

} // namespace

namespace CallerAuthority {

bool isAuthorized(const QString &busName, const QString &action)
{
    if (busName.isEmpty()) {
        return false;
    }
    const QDBusMessage reply =
        QDBusConnection::systemBus().call(createCheck(busName, action, NoInteraction),
                                          QDBus::Block,
                                          kCheckTimeoutMs);
    return readAnswer(reply, busName, action);
}

void authorize(const QString &busName,
               const QString &action,
               QObject *context,
               const std::function<void(bool)> &done)
{
    if (busName.isEmpty()) {
        done(false);
        return;
    }
    // The user may take any time to type the password
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::systemBus().asyncCall(createCheck(busName, action, AllowUserInteraction),
                                               INT_MAX),
        context);
    QObject::connect(watcher,
                     &QDBusPendingCallWatcher::finished,
                     context,
                     [busName, action, done](QDBusPendingCallWatcher *finished) {
                         finished->deleteLater();
                         done(readAnswer(finished->reply(), busName, action));
                     });
}

bool isRoot(const QString &busName)
{
    const QDBusReply<uint> uid = QDBusConnection::systemBus().interface()->serviceUid(busName);
    return uid.isValid() && uid.value() == 0;
}

} // namespace CallerAuthority

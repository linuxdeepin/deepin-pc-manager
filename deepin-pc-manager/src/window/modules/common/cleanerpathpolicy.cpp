// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "cleanerpathpolicy.h"

#include "common.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {
// Absolute and without "..", "." or duplicated separators
bool isNormalized(const QString &path)
{
    return QDir::isAbsolutePath(path) && QDir::cleanPath(path) == path;
}
} // namespace

namespace CleanerPathPolicy {

QStringList loadLogBases(const QString &jsonPath)
{
    QStringList bases;
    QFile file(jsonPath);
    if (!file.open(QFile::ReadOnly)) {
        qWarning() << "[CleanerPathPolicy] can not open" << jsonPath;
        return bases;
    }

    const QJsonArray items =
        QJsonDocument::fromJson(file.readAll()).object().value("whitepaths").toArray();
    for (const QJsonValue &item : items) {
        const QString base = item.toObject().value("white_path").toString();
        if (isNormalized(base)) {
            bases.append(base);
        }
    }
    return bases;
}

QStringList defaultArchiveDirs()
{
    return { CLEANER_SYSTEM_CACHE_APT_PATH, CLEANER_SYSTEM_CACHE_LASTORE_PATH };
}

bool isJournalFile(const QString &path)
{
    return isNormalized(path) && path.startsWith("/var/log/journal/");
}

bool isSystemCleanable(const QString &path,
                       const QStringList &logBases,
                       const QStringList &archiveDirs)
{
    if (!isNormalized(path)) {
        return false;
    }

    const QString dir = QFileInfo(path).path();
    if (QFileInfo(dir).canonicalFilePath() != dir) {
        return false;
    }

    if (archiveDirs.contains(dir)) {
        return path.endsWith(".deb");
    }

    for (const QString &base : logBases) {
        if (QFileInfo(base).path() == dir
            && (path.startsWith(base + ".") || path.startsWith(base + "-"))) {
            return true;
        }
    }
    return false;
}

bool isUserCleanable(const QString &path, const QString &homePath)
{
    return isNormalized(path) && isNormalized(homePath) && homePath != "/"
        && path.startsWith(homePath + "/");
}

} // namespace CleanerPathPolicy

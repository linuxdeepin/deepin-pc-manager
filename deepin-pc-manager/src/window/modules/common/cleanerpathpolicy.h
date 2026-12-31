// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CLEANERPATHPOLICY_H
#define CLEANERPATHPOLICY_H

#include <QString>
#include <QStringList>

// Decides which files the cleaner may delete, and with which privileges.
// The root daemon must only delete what isSystemCleanable() accepts: its callers are
// unprivileged, so the paths it receives cannot be trusted.
namespace CleanerPathPolicy {

// Base log files listed in cleanerwhite.json (e.g. /var/log/syslog)
QStringList loadLogBases(const QString &jsonPath);

// Directories holding the downloaded deb packages
QStringList defaultArchiveDirs();

// File below /var/log/journal. Never deleted directly, journalctl vacuums them
bool isJournalFile(const QString &path);

// Rotated copy of a listed log (syslog.1, syslog.2.gz...), or a deb directly inside an
// archive directory. Paths that go through a symlinked directory are rejected.
bool isSystemCleanable(const QString &path,
                       const QStringList &logBases,
                       const QStringList &archiveDirs = defaultArchiveDirs());

// File inside the user's home, deleted with the privileges of the user. A directory of the home
// may be a link to another disk (e.g. ~/.cache): the scan does not follow the links below it.
bool isUserCleanable(const QString &path, const QString &homePath);

} // namespace CleanerPathPolicy

#endif // CLEANERPATHPOLICY_H

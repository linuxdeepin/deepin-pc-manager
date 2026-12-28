// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "memoryusage.h"

#include <QFile>

int usedMemoryPercent(const QString &path)
{
    QFile file(path);
    if (!file.open(QFile::ReadOnly)) {
        return -1;
    }

    // "MemTotal:       24515072 kB"
    qint64 total = -1;
    qint64 available = -1;
    const QList<QByteArray> lines = file.readAll().split('\n');
    for (const QByteArray &line : lines) {
        const QList<QByteArray> fields = line.simplified().split(' ');
        if (fields.size() < 2) {
            continue;
        }
        bool isNumber = false;
        const qint64 value = fields.at(1).toLongLong(&isNumber);
        if (!isNumber) {
            continue;
        }
        if (fields.at(0) == "MemTotal:") {
            total = value;
        } else if (fields.at(0) == "MemAvailable:") {
            available = value;
        }
    }

    if (total <= 0 || available < 0 || available > total) {
        return -1;
    }
    return qRound(100.0 * (total - available) / total);
}

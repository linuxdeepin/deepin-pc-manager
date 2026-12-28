// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MEMORYUSAGE_H
#define MEMORYUSAGE_H

#include <QString>

// Percentage (0-100) of the memory that programs can not get any more, -1 if unknown.
// Caches that the kernel can free count as available
int usedMemoryPercent(const QString &path = "/proc/meminfo");

#endif // MEMORYUSAGE_H

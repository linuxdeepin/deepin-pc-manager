// SPDX-FileCopyrightText: 2024-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "defsecuritytoolswineinstaller.h"
#include "window/modules/common/applicationmanager.h"

#include <QProcess>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDebug>

DefSecurityToolsWineInstaller::DefSecurityToolsWineInstaller(QObject *parent)
    : DefSecurityToolsBaseInstaller(parent)
{
}

DefSecurityToolsWineInstaller::~DefSecurityToolsWineInstaller()
{
}

void DefSecurityToolsWineInstaller::showtool(const QStringList &strParams)
{
    Q_UNUSED(strParams);
    ApplicationManager().launch(m_info.strReserve);
}

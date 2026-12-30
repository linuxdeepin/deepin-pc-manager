// Copyright (C) 2021 ~ 2021 Deepin Technology Co., Ltd.
// SPDX-FileCopyrightText: 2024-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "deepindefendersettingsInvoker.h"

#include <QDebug>
#include <QGSettings>
#include <QVariant>

// QGSettings返回的键名为驼峰形式：close-type -> closeType
static QString toCamelCase(const QString &key)
{
    QString result;
    bool isUpper = false;
    for (const QChar &c : key) {
        if (c == '-') {
            isUpper = true;
            continue;
        }
        result.append(isUpper ? c.toUpper() : c);
        isUpper = false;
    }
    return result;
}

DeepinDefenderSettingsInvoker::DeepinDefenderSettingsInvoker(const QByteArray &schema_id,
                                                             const QByteArray &path,
                                                             QObject *parent)
    : QObject(parent)
    , m_settings(nullptr)
{
    // schema未安装时GSettings会终止进程
    if (!QGSettings::isSchemaInstalled(schema_id)) {
        qWarning() << "[DeepinDefenderSettingsInvoker] schema not installed :" << schema_id;
        return;
    }
    m_settings = new QGSettings(schema_id, path, this);
    m_keys = m_settings->keys();
}

QVariant DeepinDefenderSettingsInvoker::GetValue(const QString &key) const
{
    return hasKey(key) ? m_settings->get(key) : QVariant();
}

void DeepinDefenderSettingsInvoker::SetValue(const QString &key, const QVariant &value)
{
    if (hasKey(key) && !m_settings->trySet(key, value)) {
        qWarning() << "[DeepinDefenderSettingsInvoker] can not set" << key << "to" << value;
    }
}

void DeepinDefenderSettingsInvoker::Reset(const QString &key)
{
    if (hasKey(key)) {
        m_settings->reset(key);
    }
}

// 访问不存在的键同样会终止进程
bool DeepinDefenderSettingsInvoker::hasKey(const QString &key) const
{
    if (!m_settings) {
        return false;
    }
    if (!m_keys.contains(toCamelCase(key))) {
        qWarning() << "[DeepinDefenderSettingsInvoker] unknown key :" << key;
        return false;
    }
    return true;
}

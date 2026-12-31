// Copyright (C) 2019 ~ 2019 Deepin Technology Co., Ltd.
// SPDX-FileCopyrightText: 2024-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "window/modules/common/defenderlauncherinfo.h"
#include "daemon_adaptor.h"

#include <DGuiApplicationHelper>

#include <QObject>

class StartupMonitor;
class DBusInvokerInterface;
class DefenderAuthorityWrapper;

// 系统配置
namespace def {
class SystemSettings;
}

class QGSettings;
class QDBusContext;

using namespace def;

DCORE_USE_NAMESPACE
class AppsStartToEnd;

class OperateDBusData : public QObject
    , protected QDBusContext
{
    Q_OBJECT

public:
    explicit OperateDBusData(QObject *parent = nullptr);

    ~OperateDBusData();

public Q_SLOTS:
    // 接口
    void StartApp();
    void ExitApp();
    void preInitialize();

    // 开机自启动管理
    bool startLauncherManage();
    QString getAppsInfoEnable();
    QString getAppsInfoDisable();
    bool isAutostart(QString sPath);
    bool exeAutostart(int nStatus, QString sPath);

    // 垃圾清理 回收站/日志/缓存/痕迹
    QStringList GetTrashInfoList();
    QStringList GetLogInfoList();
    QStringList GetCacheInfoList();
    QStringList GetHistoryInfoList();
    QString GetBrowserCookiesInfoList();
    QString GetAppTrashInfoList();
    void DeleteSpecifiedFiles(QStringList);

    // 请求开始垃圾文件扫描
    void RequestStartTrashScan();
    // 请求清理选中的垃圾文件
    void RequestCleanSelectTrash();

    QString GetSystemArchitecture();

    void RequestAuthWithID(const QString &, int);
    void ModulesRequestAuthorityActived();

private:
    // 一次垃圾扫描的累计结果，每次扫描使用各自的对象
    struct CleanerSum {
        QStringList files;
        double size = 0; // byte
    };

    // 初始化
    void initialize();
    // 校验调用者
    bool isValidInvoker();
    void refreshData(bool bAdd, QString sID);
    void OnLauncherItemChanged(const QString &, const LauncherItemInfo &, qint64);
    // 初始化获取系统架构
    void initSystemArchitecture();
    // 扫描各类垃圾，并将可清理的文件累计到sum
    QStringList scanTrash(CleanerSum &sum);
    QStringList scanLogs(CleanerSum &sum);
    QStringList scanCache(CleanerSum &sum);
    QString scanApps(CleanerSum &sum);
    // 首页体检垃圾清理项
    CleanerSum getCleanerSum();
    // 首页体检清理所有垃圾
    void DeleteAllCleaner();

Q_SIGNALS:
    // 开机自启动管理
    void AccessRefreshData(bool bAdd, QString sID);

    void NotifyAuthStarted();
    void NotifyAuthFinished();
    void NotifyAuthResult(const QString &, int, bool);

    // remain: 未能清理的文件大小，byte
    void CleanSelectTrashFinished(double remain);
    void TrashScanFinished(double);

private:
    DaemonAdaptor *m_daemonAdaptor;
    QGSettings *m_gsetting; // gsetting配置对象
    SystemSettings *m_sysSettings; // 系统配置

    // 开机自启动管理
    QMap<QString, QString> m_mapEnable; // 不允许自启动数据容器
    QMap<QString, QString> m_mapDisable; // 允许自启动数据容器
    QStringList m_enableData;
    QStringList m_disableData;
    QString m_enableAppsInfo;
    QString m_disableAppsInfo;
    DBusInvokerInterface *m_launcherInter; // 取应用数据接口
    DBusInvokerInterface *m_startManagerInterface; // 自启动接口

    // 垃圾清理
    DBusInvokerInterface *m_managerInter; // 检查/var/cache/apt/archives下，可安全删除的deb包
    /// 首页垃圾清理
    // 首页垃圾清理扫描结果可清理文件路径列表
    QStringList m_homepageCleanerResultFileList;
    // 首页垃圾清理扫描结果可清理文件总大小，byte
    double m_homepageCleanerResultSize = 0;

    // 系统服务
    DBusInvokerInterface *m_rootMonitorDBusInter;

    // 系统架构
    QString m_sSystemArchitecture;

    // 提权管理
    DefenderAuthorityWrapper *m_authWrapper;
};

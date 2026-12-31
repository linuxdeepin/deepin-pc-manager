// Copyright (C) 2019 ~ 2023 Deepin Technology Co., Ltd.
// SPDX-FileCopyrightText: 2024-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "netcheckdbusinter.h"
#include "netchecksyssrvmodel.h"
#include "authority/callerauthority.h"

#include <QtConcurrent/QtConcurrent>
#include <QDBusContext>
#include <QDebug>

NetCheckDBusInter::NetCheckDBusInter(QObject *parent)
    : QObject(parent)
    , m_adaptor(new NetcheckAdaptor(this))
    , m_netCheckSrvModelThread(nullptr)
    , m_netCheckModel(new NetCheckSysSrvModel(this))
{
    // 先注册对象，服务名一出现就会收到调用
    if (!QDBusConnection::systemBus().registerObject(NET_CHECK_DBUS_PATH, this)
        || !QDBusConnection::systemBus().registerService(NET_CHECK_DBUS_NAME)) {
        exit(0);
    }

    // 文件审计线程
    m_netCheckSrvModelThread = new QThread;
    m_netCheckModel = new NetCheckSysSrvModel();
    m_netCheckModel->moveToThread(m_netCheckSrvModelThread);

    // 连接信号
    connect(m_netCheckSrvModelThread, &QThread::started, m_netCheckModel, &NetCheckSysSrvModel::initData);
    connect(this, &NetCheckDBusInter::sendCheckNetDevice, m_netCheckModel, &NetCheckSysSrvModel::startCheckNetDevice);
    connect(this, &NetCheckDBusInter::sendCheckNetConnSetting, m_netCheckModel, &NetCheckSysSrvModel::startCheckNetConnSetting);
    connect(this, &NetCheckDBusInter::sendCheckNetDHCP, m_netCheckModel, &NetCheckSysSrvModel::startCheckNetDHCP);
    connect(this, &NetCheckDBusInter::sendCheckNetDNS, m_netCheckModel, &NetCheckSysSrvModel::startCheckNetDNS);
    connect(this, &NetCheckDBusInter::sendCheckNetHost, m_netCheckModel, &NetCheckSysSrvModel::startCheckNetHost);
    connect(this, &NetCheckDBusInter::sendCheckNetConn, m_netCheckModel, &NetCheckSysSrvModel::startCheckNetConn);

    connect(m_netCheckModel, &NetCheckSysSrvModel::sendCheckNetDevice, this, &NetCheckDBusInter::acceptCheckNetDevice);
    connect(m_netCheckModel, &NetCheckSysSrvModel::sendCheckNetConnSetting, this, &NetCheckDBusInter::acceptCheckNetConnSetting);
    connect(m_netCheckModel, &NetCheckSysSrvModel::sendCheckNetDHCP, this, &NetCheckDBusInter::acceptCheckNetDHCP);
    connect(m_netCheckModel, &NetCheckSysSrvModel::sendCheckNetDNS, this, &NetCheckDBusInter::acceptCheckNetDNS);
    connect(m_netCheckModel, &NetCheckSysSrvModel::sendCheckNetHost, this, &NetCheckDBusInter::acceptCheckNetHost);
    connect(m_netCheckModel, &NetCheckSysSrvModel::sendCheckNetConn, this, &NetCheckDBusInter::acceptCheckNetConn);

    //启动线程
    m_netCheckSrvModelThread->start();
}

NetCheckDBusInter::~NetCheckDBusInter()
{
}

void NetCheckDBusInter::StartApp()
{
}

void NetCheckDBusInter::ExitApp()
{
    // 停止服务会影响所有用户，只允许root调用
    if (calledFromDBus() && !CallerAuthority::isRoot(message().service())) {
        sendErrorReply(QDBusError::AccessDenied, "not authorized");
        return;
    }
    qApp->exit();
}

// 网络硬件检测
void NetCheckDBusInter::StartCheckNetDevice()
{
    if (!isValidInvoker()) {
        qDebug() << Q_FUNC_INFO << "invalid invoker!";
        return;
    }
    m_isNetChecking = true;
    Q_EMIT sendCheckNetDevice();
}
// 网络连接配置检测
void NetCheckDBusInter::StartCheckNetConnSetting()
{
    if (!isValidInvoker()) {
        qDebug() << Q_FUNC_INFO << "invalid invoker!";
        return;
    }
    Q_EMIT sendCheckNetConnSetting();
}
// DHCP检测
void NetCheckDBusInter::StartCheckNetDHCP()
{
    if (!isValidInvoker()) {
        qDebug() << Q_FUNC_INFO << "invalid invoker!";
        return;
    }
    Q_EMIT sendCheckNetDHCP();
}
// DNS检测
void NetCheckDBusInter::StartCheckNetDNS()
{
    if (!isValidInvoker()) {
        qDebug() << Q_FUNC_INFO << "invalid invoker!";
        return;
    }
    Q_EMIT sendCheckNetDNS();
}
// host检测
void NetCheckDBusInter::StartCheckNetHost()
{
    if (!isValidInvoker()) {
        qDebug() << Q_FUNC_INFO << "invalid invoker!";
        return;
    }
    Q_EMIT sendCheckNetHost();
}
// 网络连接访问检测
void NetCheckDBusInter::StartCheckNetConn(QString url)
{
    if (!isValidInvoker()) {
        qDebug() << Q_FUNC_INFO << "invalid invoker!";
        return;
    }
    Q_EMIT sendCheckNetConn(url);
}

// 接收网络硬件检测结果
void NetCheckDBusInter::acceptCheckNetDevice(int result)
{
    Q_EMIT NotifyCheckNetDevice(result);
}
// 接收网络连接配置检测结果
void NetCheckDBusInter::acceptCheckNetConnSetting(int result)
{
    Q_EMIT NotifyCheckNetConnSetting(result);
}
// 接收DHCP检测结果
void NetCheckDBusInter::acceptCheckNetDHCP(int result)
{
    Q_EMIT NotifyCheckNetDHCP(result);
}
// 接收DNS检测结果
void NetCheckDBusInter::acceptCheckNetDNS(int result)
{
    Q_EMIT NotifyCheckNetDNS(result);
}
// 接收host检测结果
void NetCheckDBusInter::acceptCheckNetHost(int result)
{
    Q_EMIT NotifyCheckNetHost(result);
}
// 接收网络连接访问检测结果
void NetCheckDBusInter::acceptCheckNetConn(int result)
{
    m_isNetChecking = false;
    Q_EMIT NotifyCheckNetConn(result);
}

// 获取网络检测状态
bool NetCheckDBusInter::GetNetCheckStatus()
{
    return m_isNetChecking;
}

void NetCheckDBusInter::SetNetCheckStatus(bool status)
{
    if (!isValidInvoker()) {
        qDebug() << Q_FUNC_INFO << "invalid invoker!";
        return;
    }
    m_isNetChecking = status;
}

// 校验调用者
bool NetCheckDBusInter::isValidInvoker()
{
    // 判断是否为自身调用
    if (!calledFromDBus()) {
        return true;
    }

    if (!CallerAuthority::isAuthorized(message().service(), AUTH_ACTION_USE)) {
        sendErrorReply(QDBusError::AccessDenied, "not authorized");
        return false;
    }
    return true;
}

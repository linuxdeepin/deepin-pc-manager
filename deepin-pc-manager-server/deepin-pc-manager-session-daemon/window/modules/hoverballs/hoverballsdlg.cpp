// Copyright (C) 2019 ~ 2019 Deepin Technology Co., Ltd.
// SPDX-FileCopyrightText: 2024-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "hoverballsdlg.h"

#include "memoryusage.h"

#include <QTimer>
#include <QVBoxLayout>

#define MEMORY_REFRESH_INTERVAL_MS 2000

HoverBallsDlg::HoverBallsDlg(QWidget *parent)
    : DAbstractDialog(parent)
    , m_waterProgress(nullptr)
{
    setWindowFlags(Qt::WindowCloseButtonHint | Qt::CustomizeWindowHint |Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_TranslucentBackground);
    // 初始化界面
    initUI();
}


void HoverBallsDlg::initUI()
{
    // 主布局
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // 悬浮球
    m_waterProgress = new HoverBallsProgress(this);
    m_waterProgress->start();
    m_waterProgress->setFixedSize(QSize(50, 50));
    layout->addWidget(m_waterProgress);

    // 定时刷新内存占用
    updateMemoryUsage();
    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &HoverBallsDlg::updateMemoryUsage);
    timer->start(MEMORY_REFRESH_INTERVAL_MS);
}

void HoverBallsDlg::updateMemoryUsage()
{
    const int percent = usedMemoryPercent();
    // 读取失败时不显示数值
    m_waterProgress->setTextVisible(percent >= 0);
    m_waterProgress->setValue(qMax(0, percent));
}

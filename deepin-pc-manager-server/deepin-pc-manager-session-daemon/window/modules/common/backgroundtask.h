// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QEventLoop>
#include <QFutureWatcher>
#include <QtConcurrent>

// 在线程池中执行func并返回其结果，等待期间继续处理当前线程的事件。
// 等待期间可能重入，func不得修改可被其它调用访问的数据。
template<typename Func>
auto waitInBackground(Func func) -> decltype(func())
{
    QFutureWatcher<decltype(func())> watcher;
    QEventLoop loop;
    // 完成通知由当前线程的事件循环派发，即使任务先于exec()结束也不会丢失
    QObject::connect(&watcher, &QFutureWatcherBase::finished, &loop, &QEventLoop::quit);
    watcher.setFuture(QtConcurrent::run(func));
    loop.exec();
    // 程序退出时事件循环会提前返回，result()仍会等待任务结束
    return watcher.result();
}

// SPDX-FileCopyrightText: 2017-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#ifndef HOVERBALLSPROGRESS_H
#define HOVERBALLSPROGRESS_H

#include <dtkwidget_global.h>
#include <DObject>

#include <QScopedPointer>
#include <QWidget>

DWIDGET_BEGIN_NAMESPACE

class HoverBallsProgressPrivate;
class LIBDTKWIDGETSHARED_EXPORT HoverBallsProgress : public QWidget, public DTK_CORE_NAMESPACE::DObject
{
    Q_OBJECT

    Q_PROPERTY(int value READ value WRITE setValue NOTIFY valueChanged)
public:
    explicit HoverBallsProgress(QWidget *parent = 0);
    ~HoverBallsProgress();

    int value() const;

Q_SIGNALS:
    void valueChanged();

public Q_SLOTS:
    void start();
    void stop();
    void setValue(int value);
    void setTextVisible(bool visible);

protected:
    void paintEvent(QPaintEvent *) Q_DECL_OVERRIDE;
    void changeEvent(QEvent *e) override;
    // the water only moves while the mouse is over the ball: moving it all the time keeps a
    // CPU busy in a window that is always visible
    void enterEvent(QEvent *e) override;
    void leaveEvent(QEvent *e) override;

private:
    D_DECLARE_PRIVATE(HoverBallsProgress)
};

DWIDGET_END_NAMESPACE

#endif // HOVERBALLSPROGRESS_H

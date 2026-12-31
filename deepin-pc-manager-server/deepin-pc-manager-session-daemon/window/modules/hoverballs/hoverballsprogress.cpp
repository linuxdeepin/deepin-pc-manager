// SPDX-FileCopyrightText: 2017-2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "hoverballsprogress.h"
#include "window/modules/common/compixmap.h"

#include <QtMath>
#include <QTimer>
#include <QPainter>
#include <QPainterPath>
#include <QGraphicsDropShadowEffect>
#include <QEvent>
#include <QIcon>
#include <QLinearGradient>

#include <DIconTheme>
#include <DObjectPrivate>
#include <DSvgRenderer>

DCORE_USE_NAMESPACE
DGUI_USE_NAMESPACE
DWIDGET_BEGIN_NAMESPACE

struct Pop {
    Pop(double s, double xs, double ys):
        size(s), xSpeed(xs), ySpeed(ys) {}

    double size;
    double xSpeed;
    double ySpeed;
    double xOffset = 0.0;
    double yOffset = 0.0;
};

// 不同占用程度的外观
struct Level {
    int minValue; // 不低于该值时使用
    const char *frontIcon;
    const char *backIcon;
    const char *startColor;
    const char *endColor;
};

// 按minValue从小到大排列，第一项必须为0
static const Level kLevels[] = {
    { 0, "water_blue_front", "water_blue_back", "#1F08FF", "#50FFF7" },
    { 70, "water_yellow_front", "water_yellow_back", "#DC4001", "#FFFC6E" },
    { 90, "water_red_front", "water_red_back", "#FF0202", "#E1A00D" },
};

class HoverBallsProgressPrivate: public DTK_CORE_NAMESPACE::DObjectPrivate
{
public:
    HoverBallsProgressPrivate(HoverBallsProgress *parent): DObjectPrivate(parent)
    {
        pops.append(Pop(7, -1.8, 0.6));
        pops.append(Pop(8, 1.2, 1.0));
        pops.append(Pop(11, 0.8, 1.6));
    }

    void resizePixmap(QSize sz);
    void initUI();
    void setValue(int v);
    void paint(QPainter *p);

    QImage waterFrontImage;
    QImage waterBackImage;
    QString progressText;
    QTimer *timer = Q_NULLPTR;
    QList<Pop> pops;

    int     interval = 33;
    int     value = -1;
    const Level *level = &kLevels[0];

    double  frontXOffset = 0;
    double  backXOffset = 0;

    bool    textVisible = true;

    D_DECLARE_PUBLIC(HoverBallsProgress)
};


HoverBallsProgress::HoverBallsProgress(QWidget *parent) :
    QWidget(parent), DObject(*new HoverBallsProgressPrivate(this))
{
    D_D(HoverBallsProgress);
    d->initUI();

    // apply effect
    auto effect = new QGraphicsDropShadowEffect(this);
    effect->setOffset(0, 6);
    effect->setColor(QColor(1, 153, 248, 255 * 5 / 20));
    effect->setBlurRadius(12);
    this->setGraphicsEffect(effect);
}

HoverBallsProgress::~HoverBallsProgress()
{

}

/*!
@~english
  @brief get the current progress value
 */
int HoverBallsProgress::value() const
{
    D_DC(HoverBallsProgress);
    return d->value;
}

/*!
@~english
  @brief star water animation.
 */
void HoverBallsProgress::start()
{
    D_DC(HoverBallsProgress);
    d->timer->start();
}

/*!
@~english
  @brief stop water animation.
 */
void HoverBallsProgress::stop()
{
    D_DC(HoverBallsProgress);
    d->timer->stop();
}

/*!
@~english
  @brief set the current progress 
  @param[in] value (range: 0~100)
 */
void HoverBallsProgress::setValue(int value)
{
    D_D(HoverBallsProgress);
    if (d->value == value) {
        return;
    }
    d->setValue(value);
    update();
    Q_EMIT valueChanged();
}

/*!
@~english
  @brief set progress text is visible or not
  @param[in] visible set the progress text value is visible or not(like 50% when value is 50) 
 */
void HoverBallsProgress::setTextVisible(bool visible)
{
    D_D(HoverBallsProgress);
    if (d->textVisible == visible) {
        return;
    }
    d->textVisible = visible;
    update();
}

void HoverBallsProgress::paintEvent(QPaintEvent *)
{
    D_D(HoverBallsProgress);
    QPainter p(this);
    d->paint(&p);
}

void HoverBallsProgress::changeEvent(QEvent *e)
{
    if (e->type() == QEvent::PaletteChange) {
        D_D(HoverBallsProgress);
        d->waterBackImage = QImage();
        d->waterFrontImage = QImage();
    }

    return QWidget::changeEvent(e);
}

void HoverBallsProgress::enterEvent(QEvent *e)
{
    start();
    QWidget::enterEvent(e);
}

void HoverBallsProgress::leaveEvent(QEvent *e)
{
    stop();
    QWidget::leaveEvent(e);
}

void HoverBallsProgressPrivate::resizePixmap(QSize sz)
{
    // resize water;
    auto waterWidth = 500  * sz.width() / 100;
    auto waterHeight = 110  * sz.height() / 100;
    auto waterSize = QSizeF(waterWidth, waterHeight).toSize();

    if (waterFrontImage.size() != waterSize) {
        QIcon renderer = DIconTheme::findQIcon(level->frontIcon);
        QImage image(waterWidth, waterHeight, QImage::Format_ARGB32);
        image.fill(Qt::transparent);  // partly transparent red-ish background
        QPainter waterPainter(&image);
        renderer.paint(&waterPainter, image.rect());
        waterFrontImage = image;
    }
    if (waterBackImage.size() != waterSize) {
        QIcon renderer = DIconTheme::findQIcon(level->backIcon);
        QImage image(waterWidth, waterHeight, QImage::Format_ARGB32);
        image.fill(Qt::transparent);  // partly transparent red-ish background
        QPainter waterPainter(&image);
        renderer.paint(&waterPainter, image.rect());
        waterBackImage = image;
    }
}

void HoverBallsProgressPrivate::initUI()
{
    D_Q(HoverBallsProgress);
    q->setMinimumSize(100, 100);

    timer = new QTimer(q);
    timer->setInterval(interval);
    resizePixmap(q->size());
    frontXOffset = q->width();
    backXOffset = 0;

    q->connect(timer, &QTimer::timeout, q, [ = ] {
        // interval can not be zero, and limit to 1
        interval = (interval < 1) ? 1 : interval;

        // move 60% per second
        double frontXDeta = 40.0 / (1000.0 / interval);
        // move 90% per second
        double backXDeta = 60.0 / (1000.0 / interval);

        int canvasWidth = static_cast<int>(q->width() * q->devicePixelRatioF());
        frontXOffset -= frontXDeta *canvasWidth / 100;
        backXOffset += backXDeta *canvasWidth / 100;

        if (frontXOffset > canvasWidth)
        {
            frontXOffset = canvasWidth;
        }
        if (frontXOffset < - (waterFrontImage.width() - canvasWidth))
        {
            frontXOffset = canvasWidth;
        }

        if (backXOffset > waterBackImage.width())
        {
            backXOffset = 0;
        }

        // update pop
        // move 25% per second default
        double speed = 25 / (1000.0 / interval) /** 100 / q->height()*/;
        for (auto &pop : pops)
        {
            // yOffset 0 ~ 100;
            pop.yOffset += speed * pop.ySpeed;
            if (pop.yOffset < 0) {
            }
            if (pop.yOffset > value) {
                pop.yOffset = 0;
            }
            pop.xOffset = qSin((pop.yOffset / 100) * 2 * 3.14) * 18 * pop.xSpeed + 50;
        }
        q->update();
    });
}

void HoverBallsProgressPrivate::setValue(int v)
{
    value = qBound(0, v, 100);
    progressText = QString::number(value);

    const Level *newLevel = &kLevels[0];
    for (const Level &item : kLevels) {
        if (value >= item.minValue) {
            newLevel = &item;
        }
    }
    if (newLevel != level) {
        level = newLevel;
        // 清空缓存，下次绘制时按新的颜色加载
        waterFrontImage = QImage();
        waterBackImage = QImage();
    }
}

void HoverBallsProgressPrivate::paint(QPainter *p)
{
    D_Q(HoverBallsProgress);
    p->setRenderHint(QPainter::Antialiasing);

    qreal pixelRatio = q->devicePixelRatioF();
    QRectF rect = QRectF(0, 0, q->width() * pixelRatio, q->height() * pixelRatio);
    QSize sz = QSizeF(q->width() * pixelRatio, q->height() * pixelRatio).toSize();

    resizePixmap(sz);

    int yOffset = rect.toRect().topLeft().y() + (100 - value - 10)  * sz.height() / 100;

    // draw water
    QImage waterImage = QImage(sz, QImage::Format_ARGB32_Premultiplied);
    QPainter waterPinter(&waterImage);
    waterPinter.setRenderHint(QPainter::Antialiasing);
    waterPinter.setCompositionMode(QPainter::CompositionMode_Source);

    QPointF pointStart(sz.width() / 2, 0);
    QPointF pointEnd(sz.width() / 2, sz.height());
    QLinearGradient linear(pointStart, pointEnd);
    QColor startColor(level->startColor);
    startColor.setAlphaF(1);
    QColor endColor(level->endColor);
    endColor.setAlphaF(0.28);
    linear.setColorAt(0, startColor);
    linear.setColorAt(1, endColor);
    linear.setSpread(QGradient::PadSpread);
    waterPinter.setPen(Qt::NoPen);
    waterPinter.setBrush(linear);
    waterPinter.drawEllipse(waterImage.rect().center(), sz.width() / 2 + 1, sz.height() / 2  + 1);

    waterPinter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    waterPinter.drawImage(static_cast<int>(backXOffset), yOffset, waterBackImage);
    waterPinter.drawImage(static_cast<int>(backXOffset) - waterBackImage.width(), yOffset, waterBackImage);
    waterPinter.drawImage(static_cast<int>(frontXOffset), yOffset, waterFrontImage);
    waterPinter.drawImage(static_cast<int>(frontXOffset) - waterFrontImage.width(), yOffset, waterFrontImage);

    //drwa pop
    if (value > 30) {
        for (auto &pop : pops) {
            QPainterPath popPath;
            popPath.addEllipse(pop.xOffset * sz.width() / 100, (100 - pop.yOffset) * sz.height() / 100,
                               pop.size * sz.width() / 100, pop.size * sz.height() / 100);
            QColor color(255, 255, 255, 255 * 0.3);
            waterPinter.fillPath(popPath, color);
        }
    }

    if (textVisible) {
        auto font = waterPinter.font();

        QRect rectValue;
        QSize fontTextSize;
        int actual_width;
        int actual_height;
        if (progressText == "100") {
            font.setPixelSize(sz.height() * 35 / 100);
            waterPinter.setFont(font);

            fontTextSize = QFontMetrics(font).size(Qt::TextSingleLine | Qt::AlignCenter, progressText);
            int design_width = sz.width() * 60 / 100;
            int design_height = sz.height() * 35 / 100;
            actual_width = qMax(fontTextSize.width(), design_width);
            actual_height = qMax(fontTextSize.height(), design_height);

            rectValue.setWidth(actual_width);
            rectValue.setHeight(actual_height);
            rectValue.moveCenter(rect.center().toPoint());
            waterPinter.setPen(Qt::white);
            waterPinter.drawText(rectValue, Qt::AlignCenter, progressText);

        } else {
            font.setPixelSize(sz.height() * 40 / 100);
            waterPinter.setFont(font);

            QFontMetrics numberFontMetrics(font);
            fontTextSize = numberFontMetrics.size(Qt::TextSingleLine | Qt::AlignCenter, progressText);
            int design_width = sz.width() * 45 / 100;
            int design_height = sz.height() * 40 / 100;
            actual_width = qMax(fontTextSize.width(), design_width);
            actual_height = qMax(fontTextSize.height(), design_height);

            rectValue.setWidth(actual_width);
            rectValue.setHeight(actual_height);
            rectValue.moveCenter(rect.center().toPoint());
            rectValue.moveLeft(rect.left() + rect.width() * 0.45 * 0.5);

            waterPinter.setPen(Qt::white);
            waterPinter.drawText(rectValue, Qt::AlignCenter, progressText);
            font.setPixelSize(font.pixelSize() / 2);
            waterPinter.setFont(font);

            QFontMetrics ratioFontMetrics(font);
            design_height = rect.height() * 20 / 100;
            actual_height = qMax(ratioFontMetrics.height(), design_height);
            int descent_diff = numberFontMetrics.descent() - ratioFontMetrics.descent();

            QRect rectPerent(QPoint(rectValue.right(), rectValue.bottom() - descent_diff - actual_height),
                             QPoint(rectValue.right() + rect.width() * 20 / 100, rectValue.bottom() - descent_diff));

            waterPinter.drawText(rectPerent, Qt::AlignCenter, "%");
        }
    }
    waterPinter.end();

    QPixmap maskPixmap(sz);
    maskPixmap.fill(Qt::transparent);
    QPainterPath path;
    path.addEllipse(QRectF(0, 0, sz.width(), sz.height()));
    QPainter maskPainter(&maskPixmap);
    maskPainter.setRenderHint(QPainter::Antialiasing);
    maskPainter.setPen(QPen(Qt::white, 1));
    maskPainter.fillPath(path, QBrush(Qt::white));

    QPainter::CompositionMode mode = QPainter::CompositionMode_SourceIn;
    QImage contentImage = QImage(sz, QImage::Format_ARGB32_Premultiplied);
    QPainter contentPainter(&contentImage);
    contentPainter.setCompositionMode(QPainter::CompositionMode_Source);
    contentPainter.fillRect(contentImage.rect(), Qt::transparent);
    contentPainter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    contentPainter.drawImage(0, 0, maskPixmap.toImage());
    contentPainter.setCompositionMode(mode);
    contentPainter.drawImage(0, 0, waterImage);
    contentPainter.setCompositionMode(QPainter::CompositionMode_DestinationOver);
    contentPainter.end();

    contentImage.setDevicePixelRatio(pixelRatio);
    p->drawImage(q->rect(), contentImage);
}

DWIDGET_END_NAMESPACE

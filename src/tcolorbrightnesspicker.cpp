/*
 * Copyright (C) 2026 by Andreas Theofilu <andreas@theosys.at>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301  USA
 */
#include <QPainter>
#include <QMouseEvent>

#include "tcolorbrightnesspicker.h"
#include "terror.h"

TColorBrightnessPicker::TColorBrightnessPicker(QWidget *parent)
    : QWidget(parent)
{
    DECL_TRACER("TColorBrightnessPicker::TColorBrightnessPicker(QWidget *parent)");

    setFixedWidth(44);
    setMinimumHeight(200);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName("Brightness");
    setToolTip(tr("Click or drag to change brightness. Use the Up and Down arrow keys for fine adjustment."));
}

void TColorBrightnessPicker::setValues(int hue, int saturation, int value)
{
    mHue = hue;
    mSaturation = saturation;
    mValue = value;
    update();
}

void TColorBrightnessPicker::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRectF area = gradientRect();

    // At the top, show the selected hue and saturation at
    // full brightness. At the bottom, show black.
    QLinearGradient gradient(area.topLeft(), area.bottomLeft());
    gradient.setColorAt(0.0, QColor::fromHsv(mHue, mSaturation, 255));
    gradient.setColorAt(1.0, Qt::black);

    painter.fillRect(area, gradient);

    painter.setPen(Qt::darkGray);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(area);

    // The triangle points left toward the selected brightness.
    const qreal y = area.top() + area.height() * (255 - mValue) / 255.0;

    QPolygonF triangle;
    triangle << QPointF(area.right() + 1, y)
             << QPointF(area.right() + 11, y - 6)
             << QPointF(area.right() + 11, y + 6);

    painter.setPen(QPen(Qt::black, 1));
    painter.setBrush(Qt::white);
    painter.drawPolygon(triangle);

    if (hasFocus())
    {
        painter.setPen(QPen(Qt::black, 1, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(rect().adjusted(1, 1, -2, -2));
    }
}

void TColorBrightnessPicker::mousePressEvent(QMouseEvent *event)
{
    DECL_TRACER("TColorBrightnessPicker::mousePressEvent(QMouseEvent *event)");

    if (event->button() == Qt::LeftButton)
    {
        setFocus(Qt::MouseFocusReason);
        updateFromPosition(event->position());
        event->accept();
    }
    else
        QWidget::mousePressEvent(event);
}

void TColorBrightnessPicker::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton)
    {
        updateFromPosition(event->position());
        event->accept();
    }
    else
        QWidget::mouseMoveEvent(event);
}

void TColorBrightnessPicker::keyPressEvent(QKeyEvent *event)
{
    DECL_TRACER("TColorBrightnessPicker::keyPressEvent(QKeyEvent *event)");

    switch (event->key())
    {
        case Qt::Key_Up:
            changeValue(std::min(255, mValue + 1));
            event->accept();
        break;

        case Qt::Key_Down:
            changeValue(std::max(0, mValue - 1));
            event->accept();
        break;

        case Qt::Key_Home:
            changeValue(255);
            event->accept();
        break;

        case Qt::Key_End:
            changeValue(0);
            event->accept();
        break;

        default:
            QWidget::keyPressEvent(event);
    }
}

QRectF TColorBrightnessPicker::gradientRect() const
{
    constexpr int topMargin = 8;
    constexpr int leftMargin = 3;
    constexpr int gradientWidth = 24;

    return QRectF(
        leftMargin,
        topMargin,
        gradientWidth,
        std::max(1, height() - 2 * topMargin));
}

void TColorBrightnessPicker::updateFromPosition(const QPointF &position)
{
    const QRectF area = gradientRect();

    const qreal fraction = std::clamp(
        (position.y() - area.top()) / area.height(),
        0.0,
        1.0);

    changeValue(qRound((1.0 - fraction) * 255.0));
}

void TColorBrightnessPicker::changeValue(int value)
{
    if (value == mValue)
        return;

    mValue = value;
    update();

    if (onChanged)
        onChanged(mValue);
}

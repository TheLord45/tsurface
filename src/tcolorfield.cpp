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

#include "tcolorfield.h"
#include "terror.h"

TColorField::TColorField(QWidget *parent)
    : QWidget(parent)
{
    DECL_TRACER("TColorField::TColorField(QWidget *parent)");

    setMinimumSize(320, 200);
    setAccessibleName(tr("Hue and saturation color field"));
    setToolTip(tr("Drag horizontally to change hue and vertically to change saturation."));
}

void TColorField::setValues(int hue, int saturation, int value)
{
    DECL_TRACER("TColorField::setValues(int hue, int saturation, int value)");

    mHue = hue;
    mSaturation = saturation;
    mValue = value;
    update();
}

void TColorField::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRectF area = fieldRect();

    // Full hue spectrum from red back to red.
    QLinearGradient hues(area.topLeft(), area.topRight());
    hues.setColorAt(0.0 / 6.0, QColor(255, 0, 0));
    hues.setColorAt(1.0 / 6.0, QColor(255, 255, 0));
    hues.setColorAt(2.0 / 6.0, QColor(0, 255, 0));
    hues.setColorAt(3.0 / 6.0, QColor(0, 255, 255));
    hues.setColorAt(4.0 / 6.0, QColor(0, 0, 255));
    hues.setColorAt(5.0 / 6.0, QColor(255, 0, 255));
    hues.setColorAt(6.0 / 6.0, QColor(255, 0, 0));

    painter.fillRect(area, hues);

    // White at the top gives saturation 0; transparent at
    // the bottom leaves the fully saturated hues visible.
    QLinearGradient saturation(area.topLeft(), area.bottomLeft());
    saturation.setColorAt(0.0, QColor(255, 255, 255, 255));
    saturation.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter.fillRect(area, saturation);

    painter.setPen(Qt::darkGray);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(area);

    const qreal x = area.left() + area.width() * mHue / 359.0;
    const qreal y = area.top() + area.height() * mSaturation / 255.0;

    // Contrasting selection marker.
    painter.setPen(QPen(Qt::black, 3));
    painter.drawEllipse(QPointF(x, y), 5, 5);
    painter.setPen(QPen(Qt::white, 1));
    painter.drawEllipse(QPointF(x, y), 5, 5);
}

void TColorField::mousePressEvent(QMouseEvent *event)
{
    DECL_TRACER("TColorField::mousePressEvent(QMouseEvent *event)");

    if (event->button() == Qt::LeftButton)
    {
        updateFromPosition(event->position());
        event->accept();
    }
}

void TColorField::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton)
    {
        updateFromPosition(event->position());
        event->accept();
    }
}

QRectF TColorField::fieldRect() const
{
    constexpr int margin = 8;

    return QRectF(
        margin,
        margin,
        std::max(1, width() - 2 * margin),
        std::max(1, height() - 2 * margin));
}

void TColorField::updateFromPosition(const QPointF &position)
{
    DECL_TRACER("TColorField::updateFromPosition(const QPointF &position)");

    const QRectF area = fieldRect();

    const qreal x = std::clamp((position.x() - area.left()) / area.width(), 0.0, 1.0);
    const qreal y = std::clamp((position.y() - area.top()) / area.height(), 0.0, 1.0);

    mHue = qRound(x * 359.0);
    mSaturation = qRound(y * 255.0);
    update();

    if (onChanged)
        onChanged(mHue, mSaturation);
}

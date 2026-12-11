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
#include <QMouseEvent>
#include <QPainter>

#include "tcolorpicker.h"
#include "terror.h"

TColorPicker::TColorPicker(QWidget *parent)
    : QWidget(parent)
{
    DECL_TRACER("TColorPicker::TColorPicker(QWidget *parent)");

    setMinimumSize(320, 220);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setToolTip("Click or drag to select hue and saturation.");
}

void TColorPicker::setColor(int hue, int saturation, int value)
{
    DECL_TRACER("TColorPicker::setColor(int hue, int saturation, int value)");

    mHue = hue;
    mSaturation = saturation;

    if (mValue != value) {
        mValue = value;
        mImageDirty = true;
    }

    update();
}

void TColorPicker::paintEvent(QPaintEvent *)
{
    if (width() <= 0 || height() <= 0)
        return;

    if (mImageDirty || mImage.size() != size())
        rebuildImage();

    QPainter painter(this);
    painter.drawImage(rect(), mImage);

    const int x = qRound(
        mHue * (width() - 1) / 359.0
    );

    const int y = qRound(
        (255 - mSaturation) * (height() - 1) / 255.0
    );

    // Two contrasting strokes keep the cross visible on light and
    // dark portions of the image.
    painter.setPen(QPen(Qt::black, 3));
    painter.drawLine(x - 8, y, x + 8, y);
    painter.drawLine(x, y - 8, x, y + 8);

    painter.setPen(QPen(Qt::white, 1));
    painter.drawLine(x - 8, y, x + 8, y);
    painter.drawLine(x, y - 8, x, y + 8);
}

void TColorPicker::resizeEvent(QResizeEvent *event)
{
    mImageDirty = true;
    QWidget::resizeEvent(event);
}

void TColorPicker::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        selectAt(event->position());
}

void TColorPicker::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton)
        selectAt(event->position());
}

void TColorPicker::rebuildImage()
{
    mImage = QImage(size(), QImage::Format_RGB32);

    const int maxX = std::max(1, width() - 1);
    const int maxY = std::max(1, height() - 1);

    for (int y = 0; y < height(); ++y)
    {
        QRgb *line = reinterpret_cast<QRgb *>(mImage.scanLine(y));
        const int saturation = 255 - qRound(y * 255.0 / maxY);

        for (int x = 0; x < width(); ++x)
        {
            const int hue = qRound(x * 359.0 / maxX);
            line[x] = QColor::fromHsv(hue, saturation, mValue).rgb();
        }
    }

    mImageDirty = false;
}

void TColorPicker::selectAt(const QPointF &position)
{
    DECL_TRACER("TColorPicker::selectAt(const QPointF &position)");

    const int x = std::clamp(qRound(position.x()), 0, std::max(0, width() - 1));
    const int y = std::clamp(qRound(position.y()), 0, std::max(0, height() - 1));
    const int maxX = std::max(1, width() - 1);
    const int maxY = std::max(1, height() - 1);

    mHue = qRound(x * 359.0 / maxX);
    mSaturation = 255 - qRound(y * 255.0 / maxY);

    update();

    if (onColorPicked)
        onColorPicked(mHue, mSaturation);
}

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

#include "tcolorpreview.h"
#include "tconfig.h"
#include "terror.h"

TColorPreview::TColorPreview(QWidget *parent)
    : QWidget(parent)
{
    DECL_TRACER("TColorPreview::TColorPreview(QWidget *parent)");

    setMinimumHeight(55);
    setAccessibleName("Current color preview");
}

void TColorPreview::setColor(const QColor &color)
{
    mColor = color;
    update();
}

void TColorPreview::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const QRect area = rect().adjusted(1, 1, -1, -1);

    paintCheckerboard(painter, area);
    painter.fillRect(area, mColor);
    painter.setPen(Qt::darkGray);
    painter.drawRect(area);
}

// Paint a checkerboard to make transparency visible.
void TColorPreview::paintCheckerboard(QPainter &painter, const QRect &area)
{
    int size = TConfig::Current().getTransparencySquare();

    painter.save();
    painter.setClipRect(area);

    for (int y = area.top(); y <= area.bottom(); y += size)
    {
        for (int x = area.left(); x <= area.right(); x += size)
        {
            const int column = (x - area.left()) / size;
            const int row = (y - area.top()) / size;
            const QColor color = ((column + row) % 2 == 0)
                ? TConfig::Current().getTransparencyCustomColor1()
                : TConfig::Current().getTransparencyCustomColor2();

            painter.fillRect(x, y, size, size, color);
        }
    }

    painter.restore();
}

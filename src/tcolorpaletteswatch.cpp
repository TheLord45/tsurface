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

#include "tcolorpaletteswatch.h"
#include "tconfig.h"
#include "terror.h"

TColorPaletteSwatch::TColorPaletteSwatch(int number, QWidget *parent)
    : QPushButton(parent)
{
    DECL_TRACER("TColorPaletteSwatch::TColorPaletteSwatch(int number, QWidget *parent)");

    setFixedSize(42, 42);
    setAccessibleName(QString("Palette slot %1").arg(number));
    setToolTip(tr("Palette slot %1: empty").arg(number));
}

void TColorPaletteSwatch::setColor(const QColor &color)
{
    DECL_TRACER("TColorPaletteSwatch::setColor(const QColor &color)");

    mColor = color;
    setToolTip(color.name(QColor::HexArgb).toUpper());
    update();
}

void TColorPaletteSwatch::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const QRect area = rect().adjusted(3, 3, -4, -4);

    if (mColor.isValid())
    {
        paintCheckerboard(painter, area);
        painter.fillRect(area, mColor);
    }
    else
    {
        painter.fillRect(area, QColor(245, 245, 245));
        painter.setPen(Qt::gray);
        painter.drawText(area, Qt::AlignCenter, "+");
    }

    painter.setPen(hasFocus() ? QPen(Qt::black, 2)
                              : QPen(Qt::darkGray, 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(area);
}

// Paint a checkerboard to make transparency visible.
void TColorPaletteSwatch::paintCheckerboard(QPainter &painter, const QRect &area)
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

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
#ifndef TCOLORPALETTESWATCH_H
#define TCOLORPALETTESWATCH_H

#include <QPushButton>

class TColorPaletteSwatch : public QPushButton
{
    public:
        explicit TColorPaletteSwatch(int number, QWidget *parent = nullptr);

        void setColor(const QColor &color);

    protected:
        void paintEvent(QPaintEvent *) override;

    private:
        void paintCheckerboard(QPainter &painter, const QRect &area);

        QColor mColor; // Invalid until a color is saved to this slot.
};

#endif // TCOLORPALETTESWATCH_H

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
#ifndef TCOLORBRIGHTNESSPICKER_H
#define TCOLORBRIGHTNESSPICKER_H

#include <QWidget>

class TColorBrightnessPicker : public QWidget
{
    public:
        explicit TColorBrightnessPicker(QWidget *parent = nullptr);

        void setValues(int hue, int saturation, int value);
        std::function<void(int value)> onChanged;

    protected:
        void paintEvent(QPaintEvent *) override;
        void mousePressEvent(QMouseEvent *event) override;
        void mouseMoveEvent(QMouseEvent *event) override;
        void keyPressEvent(QKeyEvent *event) override;

    private:
        QRectF gradientRect() const;
        void updateFromPosition(const QPointF &position);
        void changeValue(int value);

        int mHue{0};
        int mSaturation{0};
        int mValue{255};
};

#endif // TCOLORBRIGHTNESSPICKER_H

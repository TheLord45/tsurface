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
#ifndef TCOLORPICKER_H
#define TCOLORPICKER_H

#include <QWidget>

class TColorPicker : public QWidget
{
    public:
        explicit TColorPicker(QWidget *parent = nullptr);

        std::function<void(int, int)> onColorPicked;
        void setColor(int hue, int saturation, int value);

    protected:
        void paintEvent(QPaintEvent *) override;
        void resizeEvent(QResizeEvent *event) override;
        void mousePressEvent(QMouseEvent *event) override;
        void mouseMoveEvent(QMouseEvent *event) override;

    private:
        void rebuildImage();
        void selectAt(const QPointF &position);

        int mHue{0};
        int mSaturation{255};
        int mValue{255};
        bool mImageDirty{true};
        QImage mImage;
};

#endif // TCOLORPICKER_H

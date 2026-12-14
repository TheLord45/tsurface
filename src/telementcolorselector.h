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
#ifndef TELEMENTCOLORSELECTOR_H
#define TELEMENTCOLORSELECTOR_H

#include <QWidget>

class QLabel;
class TColorPreview;

class TElementColorSelector : public QWidget
{
    Q_OBJECT

    public:
        TElementColorSelector(QWidget *parent=nullptr);
        TElementColorSelector(const QString& name, QWidget *parent=nullptr);
        TElementColorSelector(const QColor& color, const QString& name, bool noLayout=false, QWidget *parent=nullptr);
        ~TElementColorSelector();

        QColor& getColor() { return mColor; }
        void setColor(const QColor& col);
        void setNoLayout(bool l) { mNoLayout = l; }
        void setInstance(int inst) { mInstance = inst; }
        int getInstance() { return mInstance; }

    signals:
        void colorChanged(const QColor& color, const QString& name);
        void colorChangedInst(const QColor& color, const QString& name, int instance);

    protected:
        void onButtonClicked();

    private:
        void init();

        QString mName;
        QColor mColor;
        QWidget *mParent{nullptr};
//        QLabel *mLabel{nullptr};
        TColorPreview *mColorPreview{nullptr};
        bool mNoLayout{false};
        int mInstance{-1};
};

#endif // TELEMENTCOLORSELECTOR_H

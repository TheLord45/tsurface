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
#ifndef TCOLORDIALOG_H
#define TCOLORDIALOG_H

#include <QDialog>

class QSpinBox;
class QLineEdit;
class QComboBox;
class TColorBrightnessPicker;
class TColorPaletteSwatch;
class TColorField;
class TColorPreview;

class TColorDialog : public QDialog
{
    public:
        explicit TColorDialog(const QColor &initial = QColor(Qt::white), QWidget *parent = nullptr);

        QColor color() const { return mColor; }
        void setColor(const QColor &color);

        static QColor getColor(const QColor &initial = QColor(Qt::white), QWidget *parent = nullptr);

    private:
        static constexpr int mPaletteSize = 16;
        QSpinBox *makeSpinBox(int minimum, int maximum);
        void saveToSlot(int index);
        void updateFromHsv();
        void refreshControls();
        void fillColors();
        QIcon colorIcon(const QColor &color) const;
        void saveSelectedColors();

        QColor mColor{Qt::white};
        int mHsvHue{0};
        int mHsvSaturation{0};
        int mHsvValue{255};

        std::array<QColor, mPaletteSize> mPalette;
        std::array<TColorPaletteSwatch *, mPaletteSize> mSwatches{};
        int mNextReplacement{0};
        int mCurrentSwatch{-1};

        TColorField *mField{nullptr};
        TColorPreview *mPreview{nullptr};

        QSpinBox *mHue{nullptr};
        QSpinBox *mSaturation{nullptr};
        QSpinBox *mValue{nullptr};

        QSpinBox *mRed{nullptr};
        QSpinBox *mGreen{nullptr};
        QSpinBox *mBlue{nullptr};
        QSpinBox *mTransparency{nullptr};

        QLineEdit *mHex{nullptr};
        TColorBrightnessPicker *mBrightness{nullptr};
        QComboBox *mColorList{nullptr};
        QStringList mPaletteList;
        int mCurrentPalette{0};
        QVector<QColor> mSelectedColors;
};

#endif // TCOLORDIALOG_H

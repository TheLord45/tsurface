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
#ifndef TPALETTEDIALOG_H
#define TPALETTEDIALOG_H

#include <QDialog>

// Hue and saturation are stored separately so that they are not lost
// when brightness is zero or saturation is zero.
struct ColorEntry
{
    QString name;         // Name of the color
    int index{0};         // Index number
    int hue{0};           // 0..359
    int saturation{255};  // 0..255
    int value{255};       // 0..255
    int alpha{255};       // 0..255; 255 is opaque

    QColor color() const
    {
        return QColor::fromHsv(hue, saturation, value, alpha);
    }
};

struct Palette
{
    QString name;
    QVector<ColorEntry> colors;
};

class TColorPicker;

namespace Ui {
    class TPaletteDialog;
}

class TPaletteDialog : public QDialog
{
        Q_OBJECT

    public:
        explicit TPaletteDialog(QWidget *parent = nullptr);
        ~TPaletteDialog();

        bool hasChanged() { return mHasChanged; }

    protected:
        QByteArray paletteToJson(const Palette &palette) const;
        bool readInteger(const QJsonObject &object, const QString &key, int minimum, int maximum, int &result) const;
        bool paletteFromJson(const QByteArray &data, Palette &result, QString &error) const;

    private slots:
        void on_comboBoxPalette_currentIndexChanged(int index);
        void on_pushButtonNew_clicked();
        void on_pushButtonCopy_clicked();
        void on_pushButtonPaste_clicked();
        void on_pushButtonRename_clicked();
        void on_pushButtonRemove_clicked();
        void on_pushButtonSetActive_clicked();
        void on_pushButtonImport_clicked();
        void on_pushButtonExport_clicked();
        void on_spinBoxIndex_editingFinished();
        void on_lineEditName_textEdited(const QString &arg1);
        void on_pushButtonAddEntry_clicked();
        void on_pushButtonCopyEntry_clicked();
        void on_pushButtonPasteEntry_clicked();
        void on_pushButtonClearEntry_clicked();
        void on_spinBoxHue_valueChanged(int arg1);
        void on_spinBoxSat_valueChanged(int arg1);
        void on_spinBoxBright_valueChanged(int arg1);
        void on_spinBoxRed_valueChanged(int arg1);
        void on_spinBoxGreen_valueChanged(int arg1);
        void on_spinBoxBlue_valueChanged(int arg1);
        void on_spinBoxOpacity_valueChanged(int arg1);
        void on_lineEditHex_editingFinished();
        void on_pushButtonCommit_clicked();
        void on_pushButtonReset_clicked();
        void on_listWidgetColors_currentRowChanged(int currentRow);
        void on_horizontalSliderOpacity_valueChanged(int value);
        void on_verticalSliderBrightness_valueChanged(int value);


    private:
        Ui::TPaletteDialog *ui;

        void init();
        Palette &currentPalette() { return mPalettes[mCurrentPalette]; }
        ColorEntry &currentColor() { return currentPalette().colors[mCurrentColor]; }
        QString uniquePaletteName(const QString &requested) const;
        QString uniqueColorName(const QString &requested) const;
        void updateFromRgb();
        bool paletteExist(const QString& name) const;
        bool colorExist(const QString& name) const;
        int nextIndex();

        void addPalette(Palette palette);
        void refreshPaletteList();
        QIcon colorIcon(const QColor &color) const;
        QString colorLabel(const int index, const int number=-1) const;
        void refreshColorList();
        void refreshCurrentListItem();
        void refreshEditor(bool noColors=false);
        void refreshPasteButton();

        QVector<Palette> mPalettes;
        int mCurrentPalette{0};
        int mCurrentColor{0};
        int mActivePalette{0};
        bool mHasChanged{false};

        TColorPicker *mPicker{nullptr};
};

#endif // TPALETTEDIALOG_H

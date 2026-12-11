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
#ifndef TPALETTE_H
#define TPALETTE_H

#include <QString>
#include <QList>
#include <QColor>

typedef struct PAL_ENTRY
{
    int index{0};               // The internal index number
    QString name;               // The name of the color
    QColor color;               // The color value
}PAL_ENTRY;

typedef struct PALETTE
{
    QString name;               // The name of the palette
    QList<PAL_ENTRY> colors;    // The colors contained in the palette
}PALETTE;

class TPalette
{
    public:
        static void clear();
        static TPalette *current();

        void makeDefaultPalette();
        bool readPalette(const QString& name);
        bool readPalettes();
        bool writePalettes() const;
        QStringList getPaletteNames();
        PALETTE getPalette(const QString& name);
        void setPalettes(const QList<PALETTE> &palettes) { mPalettes = palettes; }

    private:
        TPalette();     // Must never called directly!

        static TPalette *mCurrent;

        QList<PALETTE> mPalettes;
        bool mHavePalette{false};
};

#endif // TPALETTE_H

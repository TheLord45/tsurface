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
#include <filesystem>

#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>

#include "tpalette.h"
#include "tconfmain.h"
#include "terror.h"

TPalette *TPalette::mCurrent = nullptr;

namespace fs = std::filesystem;
using std::string;

TPalette::TPalette()
{
    DECL_TRACER("TPalette::TPalette()");
}

void TPalette::clear()
{
    DECL_TRACER("TPalette::clear()");

    if (mCurrent)
        delete mCurrent;

    mCurrent = nullptr;
}

TPalette *TPalette::current()
{
    if (!mCurrent)
        mCurrent = new TPalette;

    return mCurrent;
}

bool TPalette::readPalette(const QString& name)
{
    QString fFile = TConfMain::Current().getPathTemporary() + "/" + name;
    QFile pal(fFile);

    if (!pal.exists() || !fs::is_regular_file(fFile.toStdString()))
    {
        MSG_ERROR("The palette file " << name.toStdString() << " was not found!");
        return false;
    }

    if (!pal.open(QIODevice::ReadOnly))
    {
        MSG_ERROR("Error reading file \"" << fFile.toStdString() << "\": " << pal.errorString().toStdString());
        return false;
    }

    QJsonDocument doc = QJsonDocument::fromJson(pal.readAll());
    pal.close();

    QJsonObject root = doc.object();
    QJsonArray palList = root.value("paletteData").toArray();

    for (int i = 0; i < palList.count(); ++i)
    {
        PALETTE palette;
        QJsonObject entry = palList[i].toObject();
        palette.name = entry["name"].toString();
        QJsonArray colors = entry["palette"].toArray();

        for (int j = 0; j < colors.count(); ++j)
        {
            PAL_ENTRY col;
            QJsonObject jcol = colors[j].toObject();
            col.name = jcol["name"].toString();
            col.index = jcol["index"].toInt();
            col.color = QColor(jcol["color"].toString("#00000000"));
            palette.colors.append(col);
        }

        mPalettes.append(palette);
    }

    if (!mPalettes.empty())
        mHavePalette = true;

    return true;
}

bool TPalette::readPalettes()
{
    DECL_TRACER("TPalette::readPalettes()");

    QStringList palettes = TConfMain::Current().getPaletteFiles();

    if (palettes.empty())
    {
        QString palFile = TConfMain::Current().getColorFile();

        if (palFile.isEmpty())
        {
            makeDefaultPalette();
            return true;
        }

        palettes.append(palFile);
    }

    for (const QString palette : palettes)
    {
        if (!readPalette(palette))
        {
            MSG_WARNING("Couldn't get colors from file " << palette.toStdString());
        }
    }

    if (!mHavePalette)
        makeDefaultPalette();

    return true;
}

bool TPalette::writePalettes() const
{
    DECL_TRACER("TPalette::writePalettes() const");

    QJsonObject root;
    QJsonArray paletteData;

    for (PALETTE palette : mPalettes)
    {
        QJsonObject jpal;
        QJsonArray entries;
        jpal.insert("name", palette.name);

        for (PAL_ENTRY entry : palette.colors)
        {
            QJsonObject e;
            e.insert("name", entry.name);
            e.insert("index", entry.index);
            e.insert("color", entry.color.name(QColor::HexArgb));
            entries.append(e);
        }

        jpal.insert("palette", entries);
        paletteData.append(jpal);
    }

    root.insert("paletteData", paletteData);

    QJsonDocument doc;
    doc.setObject(root);
    QString metaFile = TConfMain::Current().getPathTemporary() + "/" + TConfMain::Current().getColorFile();
    QFile file(metaFile);

    if(!file.open(QIODevice::WriteOnly))
    {
        MSG_ERROR("Error opening file \"" << metaFile.toStdString() << "\" for writing!");
        return false;
    }

    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

void TPalette::makeDefaultPalette()
{
    DECL_TRACER("TPalette::makeDefaultPalette()");

    if (!mPalettes.empty())
        return;

    QList<PAL_ENTRY> palArr = {
        {  0, "VeryLightRed",    0xffff0000 },
        {  1, "LightRed",        0xffdf0000 },
        {  2, "Red",             0xffbf0000 },
        {  3, "MediumRed",       0xff9f0000 },
        {  4, "DarkRed",         0xff7f0000 },
        {  5, "VeryDarkRed",     0xff5f0000 },
        {  6, "VeryLightOrange", 0xffff8000 },
        {  7, "LightOrange",     0xffdf7000 },
        {  8, "Orange",          0xffbf6000 },
        {  9, "MediumOrange",    0xff9f5000 },
        { 10, "DarkOrange",      0xff7f4000 },
        { 11, "VeryDarkOrange",  0xff5f3000 },
        { 12, "VeryLightYellow", 0xffffff00 },
        { 13, "LightYellow",     0xffdfdf00 },
        { 14, "Yellow",          0xffbfbf00 },
        { 15, "MediumYellow",    0xff9f9f00 },
        { 16, "DarkYellow",      0xff7f7f00 },
        { 17, "VeryDarkYellow",  0xff5f5f00 },
        { 18, "VeryLightLime",   0xff80ff00 },
        { 19, "LightLime",       0xff70df00 },
        { 20, "Lime",            0xff60bf00 },
        { 21, "MediumLime",      0xff509f00 },
        { 22, "DarkLime",        0xff407f00 },
        { 23, "VeryDarkLime",    0xff304f00 },
        { 24, "VeryLightGreen",  0xff00ff00 },
        { 25, "LightGreen",      0xff00df00 },
        { 26, "Green",           0xff00bf00 },
        { 27, "MediumGreen",     0xff009f00 },
        { 28, "DarkGreen",       0xff007f00 },
        { 29, "VeryDarkGreen",   0xff005f00 },
        { 30, "VeryLightMint",   0xff00ff80 },
        { 31, "LightMint",       0xff00df70 },
        { 32, "Mint",            0xff00bf60 },
        { 33, "MediumMint",      0xff009f50 },
        { 34, "DarkMint",        0xff007f40 },
        { 35, "VeryDarkMint",    0xff005f10 },
        { 36, "VeryLightCyan",   0xff00ffff },
        { 37, "LightCyan",       0xff00dfdf },
        { 38, "Cyan",            0xff00bfbf },
        { 39, "MediumCyan",      0xff009f9f },
        { 40, "DarkCyan",        0xff007f7f },
        { 41, "VeryDarkCyan",    0xff005f5f },
        { 42, "VeryLightAqua",   0xff0080ff },
        { 43, "LightAqua",       0xff0070df },
        { 44, "Aqua",            0xff0060bf },
        { 45, "MediumAqua",      0xff00509f },
        { 46, "DarkAqua",        0xff00407f },
        { 47, "VeryDarkAqua",    0xff00305f },
        { 48, "VeryLightBlue",   0xff0000ff },
        { 49, "LightBlue",       0xff0000df },
        { 50, "Blue",            0xff0000bf },
        { 51, "MediumBlue",      0xff00009f },
        { 52, "DarkBlue",        0xff00007f },
        { 53, "VeryDarkBlue",    0xff00005f },
        { 54, "VeryLightPurple", 0xff8000ff },
        { 55, "LightPurple",     0xff7000df },
        { 56, "Purple",          0xff6000bf },
        { 57, "MediumPurple",    0xff50009f },
        { 58, "DarkPurple",      0xff40007f },
        { 59, "VeryDarkPurple",  0xff30005f },
        { 60, "VeryLightMagenta",0xffff00ff },
        { 61, "LightMagenta",    0xffdf00df },
        { 62, "Magenta",         0xffbf00bf },
        { 63, "MediumMagenta",   0xff9f009f },
        { 64, "DarkMagenta",     0xff7f007f },
        { 65, "VeryDarkMagenta", 0xff5f005f },
        { 66, "VeryLightPink",   0xffff0080 },
        { 67, "LightPink",       0xffdf0070 },
        { 68, "Pink",            0xffbf0060 },
        { 69, "MediumPink",      0xff9f0050 },
        { 70, "DarkPink",        0xff7f0040 },
        { 71, "VeryDarkPink",    0xff5f0030 },
        { 72, "White",           0xffffffff },
        { 73, "Grey1",           0xffeeeeee },
        { 74, "Grey2",           0xffdddddd },
        { 75, "Grey3",           0xffcccccc },
        { 76, "Grey4",           0xffbbbbbb },
        { 77, "Grey5",           0xffaaaaaa },
        { 78, "Grey6",           0xff999999 },
        { 79, "Grey7",           0xff888888 },
        { 80, "Grey8",           0xff777777 },
        { 81, "Grey9",           0xff666666 },
        { 82, "Grey10",          0xff555555 },
        { 83, "Grey11",          0xff444444 },
        { 84, "Grey12",          0xff333333 },
        { 85, "Grey13",          0xff222222 },
        { 86, "Grey14",          0xff111111 },
        { 87, "Black",           0xff000000 },
        { 255, "Transparent",    0x01ffffff }
    };

    palArr.last().color = QColorConstants::Transparent;
    PALETTE pal;
    pal.name = "Palette 1";
    pal.colors = palArr;
    mPalettes.append(pal);
    mHavePalette = true;
}

QStringList TPalette::getPaletteNames()
{
    DECL_TRACER("TPalette::getPaletteNames()");

    QStringList names;

    for (PALETTE palette : mPalettes)
        names.append(palette.name);

    return names;
}

PALETTE TPalette::getPalette(const QString& name)
{
    DECL_TRACER("TPalette::getPalette(const QString& name)");

    for (PALETTE palette : mPalettes)
    {
        if (palette.name == name)
            return palette;
    }

    return PALETTE();
}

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
#include <QGroupBox>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>
#include <QLineEdit>
#include <QComboBox>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QPainter>

#include "tcolordialog.h"
#include "tcolorbrightnesspicker.h"
#include "tcolorfield.h"
#include "tcolorpaletteswatch.h"
#include "tcolorpreview.h"
#include "tpalette.h"
#include "tconfig.h"
#include "terror.h"

TColorDialog::TColorDialog(const QColor &initial, QWidget *parent)
    : QDialog(parent)
{
    DECL_TRACER("TColorDialog::TColorDialog(const QColor &initial, QWidget *parent)");

    setWindowTitle(tr("Select Color"));

    // Left side: palette of colors saved during this dialog session.
    QComboBox *palettes = new QComboBox;
    mColorList = new QComboBox;
    mColorList->setMaxVisibleItems(15);
    // Load the palettes
    mPaletteList = TPalette::current()->getPaletteNames();
    palettes->setMaxVisibleItems(10);
    palettes->addItems(mPaletteList);
    palettes->setCurrentIndex(mCurrentPalette);

    connect(palettes, &QComboBox::currentIndexChanged, this, [this](int index)
    {
        mCurrentPalette = index;
        fillColors();
    });

    connect(mColorList, &QComboBox::currentIndexChanged, this, [this](int index)
    {
        if (index < 0 || mCurrentPalette < 0 || mCurrentPalette >= mPaletteList.size())
            return;

        PALETTE pal = TPalette::current()->getPalette(mPaletteList[mCurrentPalette]);

        if (index >= pal.colors.size())
            return;

        QColor color = pal.colors[index].color;
        setColor(color);
    });

    // Fill the color list
    fillColors();

    QGroupBox *paletteBox = new QGroupBox(tr("Selected colors"), this);
    QVBoxLayout *paletteLayout = new QVBoxLayout(paletteBox);
    paletteLayout->addWidget(palettes);
    paletteLayout->addWidget(mColorList);
    mSelectedColors = TConfig::Current().getColorArray();

    QGridLayout *paletteGrid = new QGridLayout;

    for (int i = 0; i < mPaletteSize; ++i)
    {
        TColorPaletteSwatch *swatch = new TColorPaletteSwatch(i + 1, paletteBox);
        mSwatches[i] = swatch;

        paletteGrid->addWidget(swatch, i / 4, i % 4);

        if (i < mSelectedColors.size())
        {
            mPalette[i] = mSelectedColors[i];
            mSwatches[i]->setColor(mSelectedColors[i]);
        }

        connect(swatch, &QPushButton::clicked, this, [this, i]
        {
            mCurrentSwatch = i;

            if (mPalette[i].isValid())
                setColor(mPalette[i]);
            else
            {
                saveToSlot(i);  // Clicking an empty slot saves the current color.
                saveSelectedColors();
            }
        });
    }

    QPushButton *addButton = new QPushButton(tr("Add current color"), paletteBox);

    connect(addButton, &QPushButton::clicked, this, [this]
    {
        // Fill empty slots first; once full, replace oldest entries.
        // If a slot is active, use it.
        int slot = mCurrentSwatch;

        if (slot < 0 || slot >= mPaletteSize || !mPalette[slot].isValid())
        {
            for (int i = 0; i < mPaletteSize; ++i)
            {
                if (!mPalette[i].isValid())
                {
                    slot = i;
                    break;
                }
            }
        }

        if (slot < 0)
            slot = mNextReplacement;

        saveToSlot(slot);
        saveSelectedColors();
        mNextReplacement = (slot + 1) % mPaletteSize;
    });

    QLabel *paletteHelp = new QLabel(tr("Click an empty slot to save the current color.\nClick a filled slot to select it."), paletteBox);
    paletteHelp->setWordWrap(true);

    paletteLayout->addLayout(paletteGrid);
    paletteLayout->addWidget(addButton);
    paletteLayout->addWidget(paletteHelp);
    paletteLayout->addStretch();

    // Right side: color field, preview, and numeric inputs.
    QVBoxLayout *rightLayout = new QVBoxLayout;

    mField = new TColorField(this);                 // color field
    mBrightness = new TColorBrightnessPicker(this); // brightness
    mPreview = new TColorPreview(this);             // color preview field

    QHBoxLayout *colorFieldLayout = new QHBoxLayout;
    colorFieldLayout->addWidget(mField, 1);
    colorFieldLayout->addWidget(mBrightness);

    rightLayout->addWidget(new QLabel(tr("Color field (hue / saturation) and brightness:"), this));
    rightLayout->addLayout(colorFieldLayout);
    rightLayout->addWidget(new QLabel(tr("Current color:"), this));
    rightLayout->addWidget(mPreview);

    mHue = makeSpinBox(0, 359);
    mSaturation = makeSpinBox(0, 255);
    mValue = makeSpinBox(0, 255);

    mRed = makeSpinBox(0, 255);
    mGreen = makeSpinBox(0, 255);
    mBlue = makeSpinBox(0, 255);
    mTransparency = makeSpinBox(0, 255);
    mTransparency->setToolTip(tr("0 = opaque; 255 = transparent"));

    mHex = new QLineEdit(this);
    mHex->setPlaceholderText("#RRGGBB or #AARRGGBB");
    mHex->setAccessibleName(tr("Hexadecimal color"));

    QFormLayout *hsvForm = new QFormLayout;
    hsvForm->addRow("Hue", mHue);
    hsvForm->addRow("Sat", mSaturation);
    hsvForm->addRow("Value", mValue);

    QFormLayout *rgbForm = new QFormLayout;
    rgbForm->addRow(tr("Red"), mRed);
    rgbForm->addRow(tr("Green"), mGreen);
    rgbForm->addRow(tr("Blue"), mBlue);
    rgbForm->addRow(tr("Opacity"), mTransparency);

    QHBoxLayout *formsLayout = new QHBoxLayout;
    formsLayout->addLayout(hsvForm);
    formsLayout->addLayout(rgbForm);

    QFormLayout *hexForm = new QFormLayout;
    hexForm->addRow(tr("Hex"), mHex);

    rightLayout->addLayout(formsLayout);
    rightLayout->addLayout(hexForm);

    QHBoxLayout *contentLayout = new QHBoxLayout;
    contentLayout->addWidget(paletteBox);
    contentLayout->addLayout(rightLayout, 1);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(contentLayout);
    mainLayout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    // Keep HSV values separately so the selected hue and saturation
    // are not lost when value or saturation is zero.
    mField->onChanged = [this](int hue, int saturation)
    {
        mHsvHue = hue;
        mHsvSaturation = saturation;
        updateFromHsv();
    };

    mBrightness->onChanged = [this](int value)
    {
        mHsvValue = value;
        updateFromHsv();
    };

    const auto hsvChanged = [this](int)
    {
        mHsvHue = mHue->value();
        mHsvSaturation = mSaturation->value();
        mHsvValue = mValue->value();
        updateFromHsv();
    };

    connect(mHue, &QSpinBox::valueChanged, this, hsvChanged);
    connect(mSaturation, &QSpinBox::valueChanged, this, hsvChanged);
    connect(mValue, &QSpinBox::valueChanged, this, hsvChanged);

    const auto rgbChanged = [this](int)
    {
        setColor(QColor(
            mRed->value(),
            mGreen->value(),
            mBlue->value(),
            255 - mTransparency->value()));
    };

    connect(mRed, &QSpinBox::valueChanged, this, rgbChanged);
    connect(mGreen, &QSpinBox::valueChanged, this, rgbChanged);
    connect(mBlue, &QSpinBox::valueChanged, this, rgbChanged);

    connect(mTransparency, &QSpinBox::valueChanged, this, [this](int transparency)
    {
        mColor.setAlpha(255 - transparency);
        refreshControls();
    });

    connect(mHex, &QLineEdit::editingFinished, this, [this]
    {
        static const QRegularExpression pattern(
            "^#(?:[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$");

        const QString text = mHex->text().trimmed();

        if (pattern.match(text).hasMatch())
        {
            const QColor parsed(text);

            if (parsed.isValid())
            {
                setColor(parsed);
                return;
            }
        }

        // Restore the previous valid value if the input is invalid.
        refreshControls();
    });

    setColor(initial.isValid() ? initial : QColor(Qt::white));
    resize(760, 540);
}

void TColorDialog::fillColors()
{
    DECL_TRACER("TColorDialog::fillColors()");

    if (!mColorList)
        return;

    mColorList->clear();

    if (mPaletteList.empty())
        return;

    const QSignalBlocker colorListBlocker(mColorList);
    const PALETTE pal = TPalette::current()->getPalette(mPaletteList[mCurrentPalette]);

    for (const PAL_ENTRY entry : pal.colors)
        mColorList->addItem(colorIcon(entry.color), entry.name);
}

QIcon TColorDialog::colorIcon(const QColor &color) const
{
    QPixmap pixmap(48, 28);
    QPainter painter(&pixmap);

    // Checkerboard makes the alpha channel visible.
    const int square = 7;

    for (int y = 0; y < pixmap.height(); y += square)
    {
        for (int x = 0; x < pixmap.width(); x += square)
        {
            const bool light = ((x / square) + (y / square)) % 2 == 0;
            painter.fillRect(
                x, y, square, square,
                light ? QColor(245, 245, 245) : QColor(180, 180, 180)
            );
        }
    }

    painter.fillRect(pixmap.rect(), color);
    painter.setPen(Qt::black);
    painter.drawRect(pixmap.rect().adjusted(0, 0, -1, -1));

    return QIcon(pixmap);
}

void TColorDialog::setColor(const QColor &color)
{
    DECL_TRACER("TColorDialog::setColor(const QColor &color)");

    if (!color.isValid())
        return;

    mColor = color.toRgb();
    const int hue = mColor.hsvHue();

    if (hue >= 0)
        mHsvHue = hue;

    mHsvValue = mColor.value();

    // Black has no meaningful saturation; retain the previous one.
    if (mHsvValue != 0)
        mHsvSaturation = mColor.hsvSaturation();

    refreshControls();
}

QColor TColorDialog::getColor(const QColor &initial, QWidget *parent)
{
    DECL_TRACER("TColorDialog::getColor(const QColor &initial, QWidget *parent)");

    TColorDialog dialog(initial, parent);

    return dialog.exec() == QDialog::Accepted
        ? dialog.color()
        : QColor();
}

QSpinBox *TColorDialog::makeSpinBox(int minimum, int maximum)
{
    auto *spin = new QSpinBox(this);
    spin->setRange(minimum, maximum);
    return spin;
}

void TColorDialog::saveToSlot(int index)
{
    DECL_TRACER("TColorDialog::saveToSlot(int index)");

    mPalette[index] = mColor;
    mSwatches[index]->setColor(mColor);
}

void TColorDialog::saveSelectedColors()
{
    DECL_TRACER("TColorDialog::saveSelectedColors()");

    mSelectedColors.clear();

    for (int i = 0; i < mPaletteSize; ++i)
    {
        if (mPalette[i].isValid())
            mSelectedColors.append(mPalette[i]);
    }

    TConfig::Current().setColorArray(mSelectedColors);
}

void TColorDialog::updateFromHsv()
{
    mColor = QColor::fromHsv(
        mHsvHue,
        mHsvSaturation,
        mHsvValue,
        mColor.alpha());

    refreshControls();
}

void TColorDialog::refreshControls()
{
    const QSignalBlocker blockHue(mHue);
    const QSignalBlocker blockSaturation(mSaturation);
    const QSignalBlocker blockValue(mValue);
    const QSignalBlocker blockRed(mRed);
    const QSignalBlocker blockGreen(mGreen);
    const QSignalBlocker blockBlue(mBlue);
    const QSignalBlocker blockTransparency(mTransparency);

    mHue->setValue(mHsvHue);
    mSaturation->setValue(mHsvSaturation);
    mValue->setValue(mHsvValue);

    mRed->setValue(mColor.red());
    mGreen->setValue(mColor.green());
    mBlue->setValue(mColor.blue());
    mTransparency->setValue(255 - mColor.alpha());

    mHex->setText(mColor.name(QColor::HexArgb).toUpper());
    mField->setValues(mHsvHue, mHsvSaturation, mHsvValue);
    mBrightness->setValues(mHsvHue, mHsvSaturation, mHsvValue);
    mPreview->setColor(mColor);
}

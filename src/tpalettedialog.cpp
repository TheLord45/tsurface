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
#include <QApplication>
#include <QClipboard>
#include <QMessageBox>
#include <QInputDialog>
#include <QFileDialog>
#include <QSaveFile>
#include <QPainter>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <qmessagebox.h>
#include <qnamespace.h>

#include "tpalettedialog.h"
#include "tcolorpicker.h"
#include "tpalette.h"
#include "ui_tpalettedialog.h"
#include "terror.h"

TPaletteDialog::TPaletteDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::TPaletteDialog)
{
    DECL_TRACER("TPaletteDialog::TPaletteDialog(QWidget *parent)");

    ui->setupUi(this);

    mPicker = ui->tcolorPicker;
    init();

    mPicker->onColorPicked = [this](int hue, int saturation)
    {
        currentColor().hue = hue;
        currentColor().saturation = saturation;

        refreshCurrentListItem();
        refreshEditor();
    };

    connect(QApplication::clipboard(), &QClipboard::dataChanged, this, [this] {
        refreshPasteButton();
    });

    refreshPaletteList();
    refreshColorList();
    refreshEditor();
    refreshPasteButton();
}

TPaletteDialog::~TPaletteDialog()
{
    DECL_TRACER("TPaletteDialog::~TPaletteDialog()");

    delete ui;
}

void TPaletteDialog::init()
{
    DECL_TRACER("TPaletteDialog::init()");

    mPalettes.clear();
    mCurrentPalette = mCurrentColor = 0;
    const QStringList palettes = TPalette::current()->getPaletteNames();

    for (const QString &pal : palettes)
    {
        const PALETTE palette = TPalette::current()->getPalette(pal);

        if (palette.name.isEmpty())
            continue;

        Palette entry;
        entry.name = palette.name;

        for (const PAL_ENTRY &palEntry : palette.colors)
        {
            ColorEntry ce;
            ce.name = palEntry.name;
            ce.index = palEntry.index;
            ce.alpha = palEntry.color.alpha();
            ce.hue = palEntry.color.hue();
            ce.saturation = palEntry.color.saturation();
            ce.value = palEntry.color.value();
            entry.colors.append(ce);
        }

        mPalettes.append(entry);
    }
}

void TPaletteDialog::updateFromRgb()
{
    const QColor color(
        ui->spinBoxRed->value(),
        ui->spinBoxGreen->value(),
        ui->spinBoxBlue->value()
    );

    int hue;
    int saturation;
    int value;
    color.getHsv(&hue, &saturation, &value);

    // Hue is undefined for greys; retain the previously selected hue.
    if (hue >= 0)
        currentColor().hue = hue;

    currentColor().saturation = saturation;
    currentColor().value = value;

    refreshCurrentListItem();
    refreshEditor(true);
};

bool TPaletteDialog::paletteExist(const QString& name) const
{
    DECL_TRACER("TPaletteDialog::paletteExist(const QString& name)");

    for (const Palette &palette : mPalettes)
    {
        if (palette.name.compare(name, Qt::CaseInsensitive) == 0)
            return true;
    }

    return false;
}

bool TPaletteDialog::colorExist(const QString& name) const
{
    DECL_TRACER("TPaletteDialog::colorExist(const QString& name)");

    for (const ColorEntry &ce : mPalettes[mCurrentPalette].colors)
    {
        if (ce.name.compare(name, Qt::CaseInsensitive) == 0)
            return true;
    }

    return false;
}

int TPaletteDialog::nextIndex()
{
    DECL_TRACER("TPaletteDialog::nextIndex()");

    if (mPalettes.empty())
        return 0;

    const QVector<ColorEntry> &ces = currentPalette().colors;

    for (int i = 0; i < 256; ++i)       // Loop through all valid indexes
    {
        bool found = false;

        for (int j = 0; j < ces.size(); ++j)    // Loop through the already existing colors
        {
            if (ces[j].index == i)      // If the index "i" exists, break ...
            {
                found = true;
                break;
            }
        }

        if (!found)     // If there was no index found, return the actual index number.
            return i;
    }

    return -1;
}

QString TPaletteDialog::uniquePaletteName(const QString &requested) const
{
    DECL_TRACER("TPaletteDialog::uniquePaletteName(const QString &requested)");

    QString base = requested.trimmed();

    if (base.isEmpty())
        base = "Palette";

    if (mPalettes.empty() || !paletteExist(base))
        return base;

    int suffix = 2;
    QString candidate;

    do
    {
        candidate = QString("%1 %2").arg(base).arg(suffix++);
    }
    while (paletteExist(candidate));

    return candidate;
}

QString TPaletteDialog::uniqueColorName(const QString& requested) const
{
    DECL_TRACER("TPaletteDialog::uniqueColorName(const QString& requested)");

    QString base = requested.trimmed();

    if (base.isEmpty())
        base = "New Color";

    if (mPalettes.empty() || mPalettes[mCurrentPalette].colors.empty() || !colorExist(base))
        return base;

    int suffix = 2;
    QString candidate;

    do
    {
        candidate = QString("%1 %2").arg(base).arg(suffix++);
    }
    while(colorExist(candidate));

    return candidate;
}

QByteArray TPaletteDialog::paletteToJson(const Palette &palette) const
{
    DECL_TRACER("TPaletteDialog::paletteToJson(const Palette &palette)");

    QJsonArray colors;

    for (const ColorEntry &entry : palette.colors)
    {
        QJsonObject color;
        color["name"] = entry.name;
        color["index"] = entry.index;
        color["hue"] = entry.hue;
        color["saturation"] = entry.saturation;
        color["value"] = entry.value;
        color["alpha"] = entry.alpha;
        colors.append(color);
    }

    QJsonObject root;
    root["format"] = "TSurface-palette-editor";
    root["version"] = 1;
    root["name"] = palette.name;
    root["colors"] = colors;

    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

bool TPaletteDialog::paletteFromJson(const QByteArray &data, Palette &result, QString &error) const
{
    DECL_TRACER("TPaletteDialog::paletteFromJson(const QByteArray &data, Palette &result, QString &error)");

    QJsonParseError parseError;

    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError ||
        !document.isObject())
    {
        error = tr("The data is not a valid JSON palette.");
        return false;
    }

    const QJsonObject root = document.object();
    int version = 0;

    if (root.value("format").toString() != "TSurface-palette-editor" ||
        !readInteger(root, "version", 1, 1, version) ||
        !root.value("name").isString() ||
        root.value("name").toString().trimmed().isEmpty() ||
        !root.value("colors").isArray())
    {
        error = tr("The palette header is invalid or unsupported.");
        return false;
    }

    const QJsonArray colors = root.value("colors").toArray();

    if (colors.isEmpty() || colors.size() > 255)
    {
        error = tr("A palette must contain between 1 and 256 colors.");
        return false;
    }

    Palette parsed;
    parsed.name = root.value("name").toString().trimmed();

    for (const QJsonValue &value : colors)
    {
        if (!value.isObject())
        {
            error = tr("A color entry is not an object.");
            return false;
        }

        const QJsonObject object = value.toObject();
        ColorEntry entry;

        if (!object.value("name").isString() ||
            !readInteger(object, "hue", 0, 359, entry.hue) ||
            !readInteger(object, "saturation", 0, 255, entry.saturation) ||
            !readInteger(object, "value", 0, 255, entry.value) ||
            !readInteger(object, "alpha", 0, 255, entry.alpha) ||
            !readInteger(object, "index", 0, 255, entry.index))
        {
            error = tr("A color entry contains invalid fields.");
            return false;
        }

        entry.name = object.value("name").toString();
        parsed.colors.append(entry);
    }

    result = parsed;
    return true;
}

bool TPaletteDialog::readInteger(const QJsonObject &object, const QString &key, int minimum, int maximum, int &result) const
{
    const QJsonValue value = object.value(key);

    if (!value.isDouble())
        return false;

    const double number = value.toDouble();

    if (!std::isfinite(number) ||
        number < minimum ||
        number > maximum ||
        std::floor(number) != number) {
        return false;
    }

    result = static_cast<int>(number);
    return true;
}

void TPaletteDialog::addPalette(Palette palette)
{
    DECL_TRACER("TPaletteDialog::addPalette(Palette palette)");

    palette.name = uniquePaletteName(palette.name);
    mPalettes.append(palette);

    mCurrentPalette = mPalettes.size() - 1;
    mCurrentColor = 0;

    refreshPaletteList();
    refreshColorList();
    refreshEditor();
}

void TPaletteDialog::refreshPaletteList()
{
    const QSignalBlocker blocker(ui->comboBoxPalette);

    ui->comboBoxPalette->clear();

    for (int i = 0; i < mPalettes.size(); ++i)
    {
        QString label = mPalettes[i].name;

        if (i == mActivePalette)
            label += tr(" (active)");

        ui->comboBoxPalette->addItem(label);
    }

    ui->comboBoxPalette->setCurrentIndex(mCurrentPalette);
    ui->pushButtonSetActive->setEnabled(mCurrentPalette != mActivePalette);
}

QIcon TPaletteDialog::colorIcon(const QColor &color) const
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

QString TPaletteDialog::colorLabel(const int index, const int number) const
{
    DECL_TRACER("TPaletteDialog::colorLabel(const int index, const int number)");

    const ColorEntry &entry = mPalettes[mCurrentPalette].colors[index];

    const QString name = entry.name.isEmpty()
        ? "(unnamed)"
        : entry.name;

    int idx = (number >= 0 ? number : index);
    QString newName = QString("%1: %2").arg(idx, 3, 10, '0').arg(name);
    MSG_DEBUG("New label(" << index << ") name: " << newName.toStdString());
    return newName;
}

void TPaletteDialog::refreshColorList()
{
    DECL_TRACER("TPaletteDialog::refreshColorList()");

    const QSignalBlocker blocker(ui->listWidgetColors);

    ui->listWidgetColors->clear();

    if (mPalettes.empty())
        return;

    const QVector<ColorEntry> &ces = currentPalette().colors;

    for (int i = 0; i < ces.size(); ++i)
    {
        QListWidgetItem *item = new QListWidgetItem(colorIcon(ces[i].color()), colorLabel(i, ces[i].index));
        item->setData(Qt::UserRole, ces[i].index);
        ui->listWidgetColors->addItem(item);
    }

    ui->listWidgetColors->setCurrentRow(mCurrentColor);

    // This also updates the active-button state after a palette switch.
    ui->pushButtonSetActive->setEnabled(mCurrentPalette != mActivePalette);
}

void TPaletteDialog::refreshCurrentListItem()
{
    QListWidgetItem *item = ui->listWidgetColors->item(mCurrentColor);

    if (!item)
        return;

    const ColorEntry &ce = currentColor();
    item->setData(Qt::UserRole, ce.index);
    item->setText(colorLabel(mCurrentColor, ce.index));
    item->setIcon(colorIcon(ce.color()));
}

void TPaletteDialog::refreshEditor(bool noColors)
{
    DECL_TRACER("TPaletteDialog::refreshEditor(bool noColors)");

    const QSignalBlocker brightnessBlocker(ui->verticalSliderBrightness);
    const QSignalBlocker transparencyBlocker(ui->horizontalSliderOpacity);
    const QSignalBlocker indexBlocker(ui->spinBoxIndex);
    const QSignalBlocker nameBlocker(ui->lineEditName);

    const QSignalBlocker hueBlocker(ui->spinBoxHue);
    const QSignalBlocker saturationBlocker(ui->spinBoxSat);
    const QSignalBlocker brightnessInputBlocker(ui->spinBoxBright);

    const QSignalBlocker redBlocker(ui->spinBoxRed);
    const QSignalBlocker greenBlocker(ui->spinBoxGreen);
    const QSignalBlocker blueBlocker(ui->spinBoxBlue);

    const QSignalBlocker transparencyInputBlocker(ui->spinBoxOpacity);
    const QSignalBlocker hexBlocker(ui->lineEditHex);

    const ColorEntry &entry = currentColor();
    const QColor color = entry.color();

    ui->verticalSliderBrightness->setValue(entry.value);
    ui->horizontalSliderOpacity->setValue(255 - entry.alpha);

    ui->spinBoxHue->setValue(entry.hue);
    ui->spinBoxSat->setValue(entry.saturation);
    ui->spinBoxBright->setValue(entry.value);

    if (!noColors)
    {
        ui->spinBoxRed->setValue(color.red());
        ui->spinBoxGreen->setValue(color.green());
        ui->spinBoxBlue->setValue(color.blue());
    }

    ui->spinBoxOpacity->setValue(255 - entry.alpha);

    ui->lineEditHex->setText(color.name(QColor::HexArgb).toUpper());

    ColorEntry ce = currentColor();
    ui->spinBoxIndex->setValue(ce.index);
    ui->lineEditName->setText(entry.name);

    mPicker->setColor(
        entry.hue,
        entry.saturation,
        entry.value
    );
}

void TPaletteDialog::refreshPasteButton()
{
    Palette unused;
    QString error;

    const bool valid = paletteFromJson(
        QApplication::clipboard()->text().toUtf8(),
        unused,
        error
    );

    ui->pushButtonPaste->setEnabled(valid);
}

void TPaletteDialog::on_comboBoxPalette_currentIndexChanged(int index)
{
    DECL_TRACER("TPaletteDialog::on_comboBoxPalette_currentIndexChanged(int index)");

    if (index < 0 || index >= mPalettes.size())
        return;

    mCurrentPalette = index;
    mCurrentColor = 0;
    refreshColorList();
    refreshEditor();
}

void TPaletteDialog::on_pushButtonNew_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonNew_clicked()");

    bool accepted = false;

    const QString name = QInputDialog::getText(
        this,
        tr("New palette"),
        tr("Palette name:"),
        QLineEdit::Normal,
        tr("Palette"),
        &accepted
    );

    if (!accepted || name.trimmed().isEmpty())
        return;

    Palette palette;
    palette.name = uniquePaletteName(name);
    palette.colors.append({"Color 1", 0, 0, 255, 255, 255});

    addPalette(palette);
}

void TPaletteDialog::on_pushButtonCopy_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonCopy_clicked()");

    QApplication::clipboard()->setText(
                    QString::fromUtf8(paletteToJson(currentPalette()))
                );
}

void TPaletteDialog::on_pushButtonPaste_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonPaste_clicked()");

    Palette palette;
    QString error;

    if (!paletteFromJson(
            QApplication::clipboard()->text().toUtf8(),
            palette,
            error)) {
        QMessageBox::warning(this, tr("Paste palette"), error);
        return;
    }

    addPalette(palette);
}

void TPaletteDialog::on_pushButtonRename_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonRename_clicked()");

    if (mCurrentPalette < 0 || mCurrentPalette > mPalettes.size())
        return;

    bool accepted = false;

    const QString name = QInputDialog::getText(
        this,
        tr("Rename palette"),
        tr("Palette name:"),
        QLineEdit::Normal,
        mPalettes[mCurrentPalette].name,
        &accepted
    );

    if (!accepted || name.trimmed().isEmpty())
        return;

    mPalettes[mCurrentPalette].name = uniquePaletteName(name);
    refreshPaletteList();
}

void TPaletteDialog::on_pushButtonRemove_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonRemove_clicked()");

    if (mPalettes.size() <= 1) {
        QMessageBox::information(
            this, tr("Remove palette"),
            tr("At least one palette must remain.")
        );
        return;
    }

    const auto answer = QMessageBox::question(
        this,
        tr("Remove palette"),
        tr("Delete palette \"%1\"?").arg(currentPalette().name)
    );

    if (answer != QMessageBox::Yes)
        return;

    const int deleted = mCurrentPalette;
    mPalettes.removeAt(deleted);

    if (mActivePalette == deleted)
        mActivePalette = 0;
    else if (mActivePalette > deleted)
        --mActivePalette;

    mCurrentPalette = std::min(deleted, static_cast<int>(mPalettes.size()) - 1);
    mCurrentColor = 0;

    refreshPaletteList();
    refreshColorList();
    refreshEditor();
}


void TPaletteDialog::on_pushButtonSetActive_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonSetActive_clicked()");

    mActivePalette = mCurrentPalette;
    refreshPaletteList();
}


void TPaletteDialog::on_pushButtonImport_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonImport_clicked()");

    const QString path = QFileDialog::getOpenFileName(
        this,
        tr("Import palette"),
        QString(),
        "JSON files (*.json);;All files (*)"
    );

    if (path.isEmpty())
        return;

    QFile file(path);

    if (!file.open(QIODevice::ReadOnly))
    {
        QMessageBox::warning(this, tr("Import failed"), file.errorString());
        return;
    }

    const QByteArray data = file.readAll();

    if (file.error() != QFileDevice::NoError)
    {
        QMessageBox::warning(this, tr("Import failed"), file.errorString());
        return;
    }

    Palette palette;
    QString error;

    if (!paletteFromJson(data, palette, error))
    {
        QMessageBox::warning(this, tr("Import failed"), error);
        return;
    }

    addPalette(palette);
}

void TPaletteDialog::on_pushButtonExport_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonExport_clicked()");

    const QString path = QFileDialog::getSaveFileName(
        this,
        tr("Export palette"),
        currentPalette().name + ".json",
        "JSON files (*.json);;All files (*)"
    );

    if (path.isEmpty())
        return;

    QSaveFile file(path);
    const QByteArray data = paletteToJson(currentPalette());

    if (!file.open(QIODevice::WriteOnly))
    {
        QMessageBox::warning(this, tr("Export failed"), file.errorString());
        return;
    }

    if (file.write(data) != data.size() || !file.commit())
    {
        QMessageBox::warning(this, tr("Export failed"), file.errorString());
    }
}

void TPaletteDialog::on_spinBoxIndex_editingFinished()
{
    DECL_TRACER("TPaletteDialog::on_spinBoxIndex_editingFinished()");

    int newIndex = ui->spinBoxIndex->value();

    if (newIndex == mCurrentColor)
        return;

    QVector<ColorEntry> &ces = currentPalette().colors;
    ces.move(mCurrentColor, newIndex);
    // Reindex the colors
    for (int idx = 0; idx < ces.size(); ++idx)
        ces[idx].index = idx;

    mCurrentColor = newIndex;
    refreshColorList();
    refreshEditor();
}

void TPaletteDialog::on_lineEditName_textEdited(const QString &arg1)
{
    DECL_TRACER("TPaletteDialog::on_lineEditName_textEdited(const QString &arg1)");

    currentColor().name = arg1;
    refreshCurrentListItem();
}

void TPaletteDialog::on_pushButtonAddEntry_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonAddEntry_clicked()");

    if (currentPalette().colors.size() >= 255)
    {
        QMessageBox::warning(this, tr("Palette full"), tr("Maximum: 255 colors."));
        return;
    }

    ColorEntry copy = currentColor();
    copy.name = uniqueColorName("New color");
    copy.index = nextIndex();
    currentPalette().colors.append(copy);
    mCurrentColor = currentPalette().colors.size() - 1;

    refreshColorList();
    refreshEditor();
}

void TPaletteDialog::on_pushButtonCopyEntry_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonCopyEntry_clicked()");

}


void TPaletteDialog::on_pushButtonPasteEntry_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonPasteEntry_clicked()");
}

void TPaletteDialog::on_pushButtonClearEntry_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonClearEntry_clicked()");

    if (currentPalette().colors.size() <= 1)
    {
        QMessageBox::information(this, tr("Clear Entry"), tr("A palette must contain at least one color."));
        return;
    }

    currentPalette().colors.removeAt(mCurrentColor);
    mCurrentColor = std::min(
        mCurrentColor,
        static_cast<int>(currentPalette().colors.size()) - 1
    );

    refreshColorList();
    refreshEditor();
}

void TPaletteDialog::on_spinBoxHue_valueChanged(int arg1)
{
    DECL_TRACER("TPaletteDialog::on_spinBoxHue_valueChanged(int arg1)");

    currentColor().hue = arg1;
     refreshCurrentListItem();
     refreshEditor();
}


void TPaletteDialog::on_spinBoxSat_valueChanged(int arg1)
{
    DECL_TRACER("TPaletteDialog::on_spinBoxSat_valueChanged(int arg1)");

    currentColor().saturation = arg1;
    refreshCurrentListItem();
    refreshEditor();
}


void TPaletteDialog::on_spinBoxBright_valueChanged(int arg1)
{
    DECL_TRACER("TPaletteDialog::on_spinBoxBright_valueChanged(int arg1)");

    currentColor().value = arg1;
    refreshCurrentListItem();
    refreshEditor();
}


void TPaletteDialog::on_spinBoxRed_valueChanged(int arg1)
{
    DECL_TRACER("TPaletteDialog::on_spinBoxRed_valueChanged(int arg1)");

    Q_UNUSED(arg1);
    updateFromRgb();
}


void TPaletteDialog::on_spinBoxGreen_valueChanged(int arg1)
{
    DECL_TRACER("TPaletteDialog::on_spinBoxGreen_valueChanged(int arg1)");

    Q_UNUSED(arg1);
    updateFromRgb();
}


void TPaletteDialog::on_spinBoxBlue_valueChanged(int arg1)
{
    DECL_TRACER("TPaletteDialog::on_spinBoxBlue_valueChanged(int arg1)");

    Q_UNUSED(arg1);
    updateFromRgb();
}


void TPaletteDialog::on_spinBoxOpacity_valueChanged(int arg1)
{
    DECL_TRACER("TPaletteDialog::on_spinBoxOpacity_valueChanged(int arg1)");

    currentColor().alpha = 255 - arg1;

    refreshCurrentListItem();
    refreshEditor();
}

void TPaletteDialog::on_lineEditHex_editingFinished()
{
    DECL_TRACER("TPaletteDialog::on_lineEditHex_editingFinished()");

    const QString text = ui->lineEditHex->text().trimmed();

    static const QRegularExpression hexPattern(
        "^#(?:[0-9A-Fa-f]{6}|[0-9A-Fa-f]{8})$"
    );

    if (!hexPattern.match(text).hasMatch())
    {
        QMessageBox::warning(
            this,
            tr("Invalid hex color"),
            "Enter #RRGGBB or #AARRGGBB."
        );

        refreshEditor();
        return;
    }

    QColor color(text);

    // A six-digit value changes RGB only.
    if (text.size() == 7)
        color.setAlpha(currentColor().alpha);

    int hue;
    int saturation;
    int value;
    int alpha;
    color.getHsv(&hue, &saturation, &value, &alpha);

    if (hue >= 0)
        currentColor().hue = hue;

    currentColor().saturation = saturation;
    currentColor().value = value;
    currentColor().alpha = alpha;

    refreshCurrentListItem();
    refreshEditor();
}

void TPaletteDialog::on_pushButtonCommit_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonCommit_clicked()");

    QList<PALETTE> palettes;

    for (int i = 0; i < mPalettes.size(); ++i)
    {
        PALETTE palette;

        palette.name = mPalettes[i].name;

        for (int j = 0; j < mPalettes[i].colors.size(); ++j)
        {
            PAL_ENTRY entry;

            entry.name = mPalettes[i].colors[j].name;
            entry.index = mPalettes[i].colors[j].index;
            entry.color = mPalettes[i].colors[j].color();
            palette.colors.append(entry);
        }

        palettes.append(palette);
    }

    TPalette::current()->setPalettes(palettes);
    mHasChanged = true;
}

void TPaletteDialog::on_pushButtonReset_clicked()
{
    DECL_TRACER("TPaletteDialog::on_pushButtonReset_clicked()");

    init();

    refreshPaletteList();
    refreshColorList();
    refreshEditor();
    refreshPasteButton();
}

void TPaletteDialog::on_listWidgetColors_currentRowChanged(int currentRow)
{
    DECL_TRACER("TPaletteDialog::on_listWidgetColors_currentRowChanged(int currentRow)");

    if (currentRow < 0 || currentRow >= currentPalette().colors.size())
        return;

    mCurrentColor = currentRow;
    refreshEditor();
}

void TPaletteDialog::on_horizontalSliderOpacity_valueChanged(int value)
{
    DECL_TRACER("TPaletteDialog::on_horizontalSliderOpacity_valueChanged(int value)");

    currentColor().alpha = 255 - value;

    refreshCurrentListItem();
    refreshEditor();
}

void TPaletteDialog::on_verticalSliderBrightness_valueChanged(int value)
{
    DECL_TRACER("TPaletteDialog::on_verticalSliderBrightness_valueChanged(int value)");

    currentColor().value = value;

    refreshCurrentListItem();
    refreshEditor();
}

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
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>

#include "telementcolorselector.h"
#include "tcolordialog.h"
#include "tcolorpreview.h"
#include "terror.h"

TElementColorSelector::TElementColorSelector(QWidget *parent)
    : QWidget(parent)
{
    DECL_TRACER("TElementColorSelector::TElementColorSelector(QWidget *parent)");

    mColor = Qt::white;
    init();
}

TElementColorSelector::TElementColorSelector(const QString& name, QWidget *parent)
    : QWidget(parent),
      mName(name)
{
    DECL_TRACER("TElementColorSelector::TElementColorSelector(const QString& name, QWidget *parent)");

    mColor = Qt::white;
    init();
}

TElementColorSelector::TElementColorSelector(const QColor& color, const QString& name, bool noLayout, QWidget *parent)
    : QWidget(parent),
      mName(name),
      mColor(color)
{
    DECL_TRACER("TElementColorSelector::TElementColorSelector(const QColor& color, const QString& name, bool noLayout, QWidget *parent)");

    mNoLayout = noLayout;
    init();
}

TElementColorSelector::~TElementColorSelector()
{
    DECL_TRACER("TElementColorSelector::~TElementColorSelector()");
}

void TElementColorSelector::init()
{
    DECL_TRACER("TElementColorSelector::init()");

    QHBoxLayout *layout = nullptr;

    if (mNoLayout && mParent)
    {
        QHBoxLayout *lay = static_cast<QHBoxLayout *>(mParent->layout());

        if (!lay)
            layout = new QHBoxLayout(this);
    }
    else
        layout = new QHBoxLayout(this);

    if (!layout)    // Should never be true but was inserted to satisfy Sonarqube.
    {
        MSG_ERROR("Couldn't allocate a new horizontal layout!");
        return;
    }

    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);

    mColorPreview = new TColorPreview;
    mColorPreview->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    mColorPreview->setMinimumHeight(0);
    mColorPreview->setColor(mColor);
    layout->addWidget(mColorPreview);

    QToolButton *button = new QToolButton;
    button->setText("...");
    layout->addWidget(button);

    connect(button, &QToolButton::clicked, this, &TElementColorSelector::onButtonClicked);
}

void TElementColorSelector::setColor(const QColor& color)
{
    DECL_TRACER("TElementColorSelector::setColor(const QColor& color)");

    mColor = color;
    mColorPreview->setColor(mColor);
}

void TElementColorSelector::onButtonClicked()
{
    DECL_TRACER("TElementColorSelector::onButtonClicked()");

    TColorDialog cdialog(mColor, this);

    if (cdialog.exec() == QDialog::Rejected)
        return;

    QColor col = cdialog.color();

    if (col != mColor)
    {
        mColor = col;
        mColorPreview->setColor(mColor);
        emit colorChanged(col, mName);
        emit colorChangedInst(col, mName, mInstance);
    }
}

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
#include <QComboBox>

#include "tpageelements.h"
#include "tobjecthandler.h"
#include "terror.h"

TPageElements::TPageElements(QComboBox *parent)
    : mParent(parent)
{
    DECL_TRACER("TPageElements::TPageElements(QWidget *parent)");
}

void TPageElements::setPage(const Page::PAGE_t *page)
{
    DECL_TRACER("TPageElements::setPage(const Page::PAGE_t *page)");

    mPage = page;
    update();
}

void TPageElements::update()
{
    DECL_TRACER("TPageElements::update()");

    if (!mParent)
    {
        MSG_ERROR("No parent ComboBox set!");
        return;
    }

    mParent->clear();    // Clear the content of the ComboBox, if there is one.

    if (!mPage || mPage->objects.empty())
        return;

    const QSignalBlocker comboBox(mParent);
    mParent->addItem("- - - - - - - - - -", 0);     // First entry is invalid!

    for (int i = 0; i < mPage->objects.size(); ++i)
    {
        QString label = QString("%1: %2 (%3)")
                        .arg(mPage->objects[i]->getButtonIndex())
                        .arg(mPage->objects[i]->getButtonName())
                        .arg(mPage->objects[i]->getTypeName());
        mParent->addItem(label, mPage->objects[i]->getButtonIndex());
    }
}

void TPageElements::setActive(int bi)
{
    DECL_TRACER("TPageElements::setActive(int bi)");

    if (!mParent || mParent->count() == 0)
        return;

    int count = mParent->count();

    for (int i = 0; i < count; ++i)
    {
        if (mParent->itemData(i) == bi)
        {
            const QSignalBlocker comboBox(mParent);
            mParent->setCurrentIndex(i);
            return;
        }
    }

    mParent->setCurrentIndex(0);
}

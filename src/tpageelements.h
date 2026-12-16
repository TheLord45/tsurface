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
#ifndef TPAGEELEMENTS_H
#define TPAGEELEMENTS_H

#include "tpagehandler.h"

class QComboBox;

class TPageElements
{
    public:
        explicit TPageElements(QComboBox *parent);

        void setPage(const Page::PAGE_t *page);
        void setActive(int bi);
        void update();

    private:
        QComboBox *mParent{nullptr};
        const Page::PAGE_t *mPage{nullptr};
};

#endif // TPAGEELEMENTS_H

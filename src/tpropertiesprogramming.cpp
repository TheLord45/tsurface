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
#include <QTableWidget>
#include <QStandardItemModel>
#include <QComboBox>
#include <QSpinBox>
#include <QIntValidator>

#include "tpropertiesprogramming.h"
#include "tvalidateport.h"
#include "telementwidgetcombo.h"
#include "telementspinbox.h"
#include "telementspinboxdouble.h"
#include "terror.h"

#define TTEXT_FEEDBACK                  0
#define TTEXT_ADDRESS_PORT              1
#define TTEXT_ADDRESS_CODE              2
#define TTEXT_CHANNEL_PORT              3
#define TTEXT_CHANNEL_CODE              4
#define TTEXT_LEVEL_CONTROL_TYPE        5
#define TTEXT_LEVEL_PORT                6
#define TTEXT_LEVEL_CODE                7
#define TTEXT_LEVEL_CONTROL_VALUE       8
#define TTEXT_LEVEL_CONTROL_REPEAT_TIME 9
#define TTEXT_LEVEL_FUNCTION            10
#define TTEXT_RANGE_LOW                 11
#define TTEXT_RANGE_HIGH                12
#define TTEXT_RANGE_DRAG_INCREMENT      13
#define TTEXT_RANGE_INVERTED            14
#define TTEXT_RANGE_TIME_UP             15
#define TTEXT_RANGE_TIME_DOWN           16
#define TTEXT_MAP_FIXED                 17  // TRUE = Map shows only defined coordinates. FALSE = Map shows real coordinates.
#define TTEXT_MAP_ZOOM                  18  // Zoom level of map (16)
#define TTEXT_MAP_PROVIDER              19  // The provider of the map (Google, Open Streetmap)
#define TTEXT_MAP_LATITUDE              20  // Latitude of map (0.0)
#define TTEXT_MAP_LONGITUDE             21  // Longitude of map (0.0)

const QStringList gMessages = {
    "Feedback",                         //  0
    "Address Port",                     //  1
    "Address Code",                     //  2
    "Channel Port",                     //  3
    "Channel Code",                     //  4
    "Level Control Type",               //  5
    "Level Port",                       //  6
    "Level Code",                       //  7
    "Level Control Value",              //  8
    "Level Control Repeat Time",        //  9
    "Level Function",                   // 10
    "Range Low",                        // 11
    "Range High",                       // 12
    "Range Drag Increment",             // 13
    "Range Inverted",                   // 14
    "Range Time Up",                    // 15
    "Range Time Down",                  // 16
    "Map Fixed",                        // 17
    "Map Zoom Level",                   // 18
    "Map Provider",                     // 19
    "Map Latitude",                     // 20
    "Map Longitude"                     // 21
};

TPropertiesProgramming::TPropertiesProgramming()
{
    DECL_TRACER("TPropertiesProgramming::TPropertiesProgramming()");

    mValidatePort = new TValidatePort(this);
    mIntValidator = new QIntValidator(this);
}

TPropertiesProgramming::TPropertiesProgramming(QTableWidget *table)
    : mTable(table)
{
    DECL_TRACER("TPropertiesProgramming::TPropertiesProgramming(QTableWidget *table)");

    mValidatePort = new TValidatePort(this);
    mIntValidator = new QIntValidator(this);

    if (table)
    {
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        connect(table, &QTableWidget::cellActivated, this, &TPropertiesProgramming::onCellActivated);
    }
    else
    {
        MSG_WARNING("Got no table object!");
    }
}

TPropertiesProgramming::~TPropertiesProgramming()
{
    DECL_TRACER("TPropertiesProgramming::~TPropertiesProgramming()");

    delete mValidatePort;
    delete mIntValidator;
}

/**
 * @brief TPropertiesProgramming::setPage
 *
 * Sets the page to the given @b page. If there were already a page assigned
 * and this page were marked as changed, it will be saved first. Then the new
 * page is assigned. Because this is for assigning a page only, no objects are
 * selected. The index @b mActObjectID is set to -1 to mark that no object is
 * selected.
 *
 * The last step is to set all values in the table so that the settings for a
 * page are visible.
 *
 * @param page
 */
void TPropertiesProgramming::setPage(Page::PAGE_t *page)
{
    DECL_TRACER("TPropertiesProgramming::setPage(Page::PAGE_t *page)");

    if (!page)
        return;

    if (mPage && mPage->pageID > 0 && mChanged)
        saveChangedData(mPage, TBL_PROGRAM);

    mChanged = false;
    mPage = page;
    mActObjectID = -1;

    switch (page->popupType)
    {
        case Page::PT_PAGE:     mStype = STATE_PAGE; break;
        case Page::PT_POPUP:    mStype = STATE_POPUP; break;
        case Page::PT_SUBPAGE:  mStype = STATE_SUBPAGE; break;

        default:
            mStype = STATE_UNKNOWN;
    }

    setTable();
}

/**
 * @brief TPropertiesProgramming::setObject
 *
 * Sets a new object. If the actual loaded object is marked as changed, all
 * values who differ from the newly retrieved object are assigned to the actual
 * one. Then the actual object is saved.
 *
 * @param id    The ID (index) of an object.
 */
void TPropertiesProgramming::setObject(int id)
{
    DECL_TRACER("TPropertiesProgramming::setObject(int id)");

    if (!mPage)
        return;

    // Check if the new ID is in range.
    if (id < 0 || id >= mPage->objects.size())
    {
        MSG_ERROR("ID " << id << " is out of range from objects for page " << mPage->pageID << "!");
        return;
    }

    if (mChanged && mActObjectID >= 0 && mActObjectID < mPage->objects.size())
    {
        mPage->objects[mActObjectID]->assignSmart(mActObject, TBL_PROGRAM);
        mChanged = false;
    }

    mActObject = mPage->objects[id]->getObject();
    mActObjectID = id;
    setSType();
}

/**
 * @brief TPropertiesProgramming::update
 *
 * This method calls @b setTable() to update the values in the table widget. It
 * is a wrapper method to be compatible with the other properties classes.
 * Beside that the name of the method makes the purpose more clear.
 */
void TPropertiesProgramming::update()
{
    DECL_TRACER("TPropertiesProgramming::update()");

    setTable();
}

void TPropertiesProgramming::setObjectType(ObjHandler::BUTTONTYPE btype, int index)
{
    DECL_TRACER("TPropertiesProgramming::setObjectType(ObjHandler::BUTTONTYPE btype, int index)");

    if (!mPage || index < 0 || index >= mPage->objects.size())
        return;

    if (index != mActObjectID)
    {
        MSG_WARNING("Type of a not loaded object changed! Loaded ID: " << mActObjectID << ". Object type to change: " << index);
        mPage->objects[index]->setObjectType(btype);
        return;
    }

    mActObject.type = btype;
    setSType();
    requestRedraw(mPage);
    mChanged = true;
}

void TPropertiesProgramming::setSType()
{
    DECL_TRACER("TPropertiesProgramming::setSType()");

    if (!mPage || mActObject.bi <= 0 || mActObjectID < 0 || mActObjectID >= mPage->objects.size())
        return;

    switch(mActObject.type)
    {
        case ObjHandler::GENERAL:
        case ObjHandler::MULTISTATE_GENERAL:
            mStype = STATE_BUTTON;
        break;

        case ObjHandler::BARGRAPH:
        case ObjHandler::MULTISTATE_BARGRAPH:
            mStype = STATE_BARGRAPH;
        break;

        case ObjHandler::TEXT_INPUT:
            mStype = STATE_INPUT;
        break;

        case ObjHandler::LISTVIEW:
            mStype = STATE_LISTVIEW;
        break;

        case ObjHandler::SUBPAGE_VIEW:
            mStype = STATE_SUBPAGE;
        break;

        case ObjHandler::MAP:
            mStype = STATE_MAP;
        break;

        default:
            mStype = STATE_UNKNOWN;
    }

    setTable();
}

void TPropertiesProgramming::setTableWidget(int row, int col, const QVariant& data, ELEMENT_TYPE_t etype)
{
    DECL_TRACER("TPropertiesProgramming::setTableWidget(int row, int col, const QVariant& data, ELEMENT_TYPE_t etype)");

    if (!mTable)
        return;

    QWidget *w = mTable->cellWidget(row, col);

    if (!w)
        return;

    QSignalBlocker sigBlock(w);

    switch(etype)
    {
        case W_COMBO:
        {
            TElementWidgetCombo *p = static_cast<TElementWidgetCombo *>(w);
            p->selectItem(data);
        }
        break;

        case W_SPINBOX:
        {
            TElementSpinBox *p = static_cast<TElementSpinBox *>(w);
            p->setValue(data.toInt());
        }
        break;

        case W_SPINBOXDOUBLE:
        {
            TElementSpinBoxDouble *p = static_cast<TElementSpinBoxDouble *>(w);
            p->setValue(data.toDouble());
        }

        default:
            return;
    }
}

void TPropertiesProgramming::updateObject()
{
    DECL_TRACER("TPropertiesProgramming::updateObject()");

    if (!mPage || mActObjectID < 0)
        return;

    mPage->objects[mActObjectID]->setObject(mActObject);
}

void TPropertiesProgramming::clear()
{
    DECL_TRACER("TPropertiesProgramming::clear()");
/*
    if (!mPage)
        return;

    if (mPage->pageID > 0 && mChanged)
        saveChangedData(mPage, TBL_PROGRAM);
*/
    mChanged = false;
    mPage = nullptr;
    mTable->clear();
    mTable->setRowCount(0);
    mTable->setColumnCount(0);
}

void TPropertiesProgramming::setTable(STATE_TYPE stype)
{
    DECL_TRACER("TPropertiesProgramming::setTable()");

    if (!mPage)
        return;

    if (stype != STATE_UNKNOWN)
        mStype = stype;

    MSG_DEBUG("mStype: " << mStype << ", stype: " << stype);

    if (!mInitialized)
        createPage();

    for (int i = 0; i < mTable->rowCount(); ++i)
        mTable->setRowHidden(i, true);

    MSG_DEBUG("Rows: " << mTable->rowCount() << ", SType: " << mStype);

    if (mStype == STATE_PAGE || mStype == STATE_POPUP || mStype == STATE_INPUT || mStype == STATE_LISTVIEW)
    {
        mTable->setRowHidden(TTEXT_ADDRESS_PORT, false);
        mTable->setRowHidden(TTEXT_ADDRESS_CODE, false);
        mTable->setRowHidden(TTEXT_CHANNEL_PORT, false);
        mTable->setRowHidden(TTEXT_CHANNEL_CODE, false);

        setTableWidget(TTEXT_ADDRESS_PORT, 1, mPage->ap, W_SPINBOX);
        setTableWidget(TTEXT_ADDRESS_CODE, 1, mPage->ad, W_SPINBOX);
        setTableWidget(TTEXT_CHANNEL_PORT, 1, mPage->cp, W_SPINBOX);
        setTableWidget(TTEXT_CHANNEL_CODE, 1, mPage->ch, W_SPINBOX);
    }
    else if (mStype == STATE_SUBPAGE)
    {
        mTable->setRowHidden(TTEXT_ADDRESS_PORT, false);
        mTable->setRowHidden(TTEXT_ADDRESS_CODE, false);

        setTableWidget(TTEXT_ADDRESS_PORT, 1, mPage->ap, W_SPINBOX);
        setTableWidget(TTEXT_ADDRESS_CODE, 1, mPage->ad, W_SPINBOX);
    }
    else if (mStype == STATE_BUTTON)
    {
        mTable->setRowHidden(TTEXT_FEEDBACK, false);
        mTable->setRowHidden(TTEXT_ADDRESS_PORT, false);
        mTable->setRowHidden(TTEXT_ADDRESS_CODE, false);
        mTable->setRowHidden(TTEXT_CHANNEL_PORT, false);
        mTable->setRowHidden(TTEXT_CHANNEL_CODE, false);
        mTable->setRowHidden(TTEXT_LEVEL_CONTROL_TYPE, false);

        setTableWidget(TTEXT_FEEDBACK, 1, mActObject.fb, W_COMBO);
        setTableWidget(TTEXT_ADDRESS_PORT, 1, mActObject.ap, W_SPINBOX);
        setTableWidget(TTEXT_ADDRESS_CODE, 1, mActObject.ad, W_SPINBOX);
        setTableWidget(TTEXT_CHANNEL_PORT, 1, mActObject.cp, W_SPINBOX);
        setTableWidget(TTEXT_CHANNEL_CODE, 1, mActObject.ch, W_SPINBOX);
        setTableWidget(TTEXT_LEVEL_CONTROL_TYPE, 1, mActObject.vt, W_COMBO);

        if (mActObject.vt == "abs")
        {
            mTable->setRowHidden(TTEXT_LEVEL_PORT, false);
            mTable->setRowHidden(TTEXT_LEVEL_CODE, false);
            mTable->setRowHidden(TTEXT_LEVEL_CONTROL_VALUE, false);
            mTable->setRowHidden(TTEXT_RANGE_LOW, false);
            mTable->setRowHidden(TTEXT_RANGE_HIGH, false);
            mTable->setRowHidden(TTEXT_RANGE_TIME_UP, false);
            mTable->setRowHidden(TTEXT_RANGE_TIME_DOWN, false);

            setTableWidget(TTEXT_LEVEL_PORT, 1, mActObject.lp, W_SPINBOX);
            setTableWidget(TTEXT_LEVEL_CODE, 1, mActObject.lv, W_SPINBOX);
            setTableWidget(TTEXT_LEVEL_CONTROL_VALUE, 1, mActObject.va, W_SPINBOX);
            setTableWidget(TTEXT_RANGE_LOW, 1, mActObject.rl, W_SPINBOX);
            setTableWidget(TTEXT_RANGE_HIGH, 1, mActObject.rh, W_SPINBOX);
            setTableWidget(TTEXT_RANGE_TIME_UP, 1, mActObject.ru, W_SPINBOX);
            setTableWidget(TTEXT_RANGE_TIME_DOWN, 1, mActObject.rd, W_SPINBOX);
        }
        else if (mActObject.vt == "rel")
        {
            mTable->setRowHidden(TTEXT_LEVEL_PORT, false);
            mTable->setRowHidden(TTEXT_LEVEL_CODE, false);
            mTable->setRowHidden(TTEXT_LEVEL_CONTROL_VALUE, false);
            mTable->setRowHidden(TTEXT_LEVEL_CONTROL_REPEAT_TIME, false);
            mTable->setRowHidden(TTEXT_RANGE_LOW, false);
            mTable->setRowHidden(TTEXT_RANGE_HIGH, false);
            mTable->setRowHidden(TTEXT_RANGE_TIME_UP, false);
            mTable->setRowHidden(TTEXT_RANGE_TIME_DOWN, false);

            setTableWidget(TTEXT_LEVEL_PORT, 1, mActObject.lp, W_SPINBOX);
            setTableWidget(TTEXT_LEVEL_CODE, 1, mActObject.lv, W_SPINBOX);
            setTableWidget(TTEXT_LEVEL_CONTROL_VALUE, 1, mActObject.va, W_SPINBOX);
            setTableWidget(TTEXT_LEVEL_CONTROL_REPEAT_TIME, 1, mActObject.rv, W_SPINBOX);
            setTableWidget(TTEXT_RANGE_LOW, 1, mActObject.rl, W_SPINBOX);
            setTableWidget(TTEXT_RANGE_HIGH, 1, mActObject.rh, W_SPINBOX);
            setTableWidget(TTEXT_RANGE_TIME_UP, 1, mActObject.ru, W_SPINBOX);
            setTableWidget(TTEXT_RANGE_TIME_DOWN, 1, mActObject.rd, W_SPINBOX);
        }
    }
    else if (mStype == STATE_MAP)
    {
        mTable->setRowHidden(TTEXT_ADDRESS_PORT, false);
        mTable->setRowHidden(TTEXT_ADDRESS_CODE, false);
        mTable->setRowHidden(TTEXT_CHANNEL_PORT, false);
        mTable->setRowHidden(TTEXT_CHANNEL_CODE, false);
        mTable->setRowHidden(TTEXT_MAP_FIXED, false);
        mTable->setRowHidden(TTEXT_MAP_ZOOM, false);
        mTable->setRowHidden(TTEXT_MAP_PROVIDER, false);

        setTableWidget(TTEXT_ADDRESS_PORT, 1, mActObject.ap, W_SPINBOX);
        setTableWidget(TTEXT_ADDRESS_CODE, 1, mActObject.ad, W_SPINBOX);
        setTableWidget(TTEXT_CHANNEL_PORT, 1, mActObject.cp, W_SPINBOX);
        setTableWidget(TTEXT_CHANNEL_CODE, 1, mActObject.ch, W_SPINBOX);
        setTableWidget(TTEXT_MAP_FIXED, 1, mActObject.map_fixed, W_COMBO);
        setTableWidget(TTEXT_MAP_ZOOM, 1, mActObject.map_zoom, W_SPINBOX);
        setTableWidget(TTEXT_MAP_PROVIDER, 1, mActObject.map_provider, W_COMBO);

        if (mActObject.map_fixed)
        {
            mTable->setRowHidden(TTEXT_MAP_LATITUDE, false);
            mTable->setRowHidden(TTEXT_MAP_LONGITUDE, false);

            setTableWidget(TTEXT_MAP_LATITUDE, 1, mActObject.map_lat, W_SPINBOXDOUBLE);
            setTableWidget(TTEXT_MAP_LONGITUDE, 1, mActObject.map_lon, W_SPINBOXDOUBLE);
        }
    }
    else if (mStype == STATE_BARGRAPH)
    {
        mTable->setRowHidden(TTEXT_ADDRESS_PORT, false);
        mTable->setRowHidden(TTEXT_ADDRESS_CODE, false);
        mTable->setRowHidden(TTEXT_CHANNEL_PORT, false);
        mTable->setRowHidden(TTEXT_CHANNEL_CODE, false);
        mTable->setRowHidden(TTEXT_LEVEL_PORT, false);
        mTable->setRowHidden(TTEXT_LEVEL_CODE, false);
        mTable->setRowHidden(TTEXT_LEVEL_FUNCTION, false);
        mTable->setRowHidden(TTEXT_RANGE_LOW, false);
        mTable->setRowHidden(TTEXT_RANGE_HIGH, false);

        setTableWidget(TTEXT_ADDRESS_PORT, 1, mActObject.ap, W_SPINBOX);
        setTableWidget(TTEXT_ADDRESS_CODE, 1, mActObject.ad, W_SPINBOX);
        setTableWidget(TTEXT_CHANNEL_PORT, 1, mActObject.cp, W_SPINBOX);
        setTableWidget(TTEXT_CHANNEL_CODE, 1, mActObject.ch, W_SPINBOX);
        setTableWidget(TTEXT_LEVEL_PORT, 1, mActObject.lp, W_SPINBOX);
        setTableWidget(TTEXT_LEVEL_CODE, 1, mActObject.lv, W_SPINBOX);
        setTableWidget(TTEXT_LEVEL_FUNCTION, 1, mActObject.lf, W_COMBO);
        setTableWidget(TTEXT_RANGE_LOW, 1, mActObject.rl, W_SPINBOX);
        setTableWidget(TTEXT_RANGE_HIGH, 1, mActObject.rh, W_SPINBOX);

        if (mActObject.lf.startsWith("drag"))
        {
            mTable->setRowHidden(TTEXT_RANGE_DRAG_INCREMENT, false);
            setTableWidget(TTEXT_RANGE_DRAG_INCREMENT, 1, mActObject.rn, W_SPINBOX);
        }

        mTable->setRowHidden(TTEXT_RANGE_INVERTED, false);
        setTableWidget(TTEXT_RANGE_INVERTED, 1, mActObject.ri, W_COMBO);

        if (mActObject.lf.startsWith("active"))
        {
            mTable->setRowHidden(TTEXT_RANGE_TIME_UP, false);
            mTable->setRowHidden(TTEXT_RANGE_TIME_DOWN, false);

            setTableWidget(TTEXT_RANGE_LOW, 1, mActObject.lu, W_SPINBOX);
            setTableWidget(TTEXT_RANGE_HIGH, 1, mActObject.ld, W_SPINBOX);
        }
    }
}

void TPropertiesProgramming::createPage()
{
    DECL_TRACER("TPropertiesProgramming::createPage()");

    if (mInitialized || !mTable)
        return;

    QSignalBlocker sigBlock(mTable);
    mTable->clear();
    mTable->setColumnCount(2);
    mTable->setRowCount(gMessages.size());

    for (int i = 0; i < gMessages.size(); ++i)
    {
        QTableWidgetItem *cell1 = new QTableWidgetItem;
        cell1->setBackground(Qt::lightGray);
        cell1->setFlags(Qt::ItemIsSelectable | Qt::ItemNeverHasChildren | Qt::ItemIsEnabled);

        switch(i)
        {
            case TTEXT_FEEDBACK:
                cell1->setText(gMessages[TTEXT_FEEDBACK]);
                mTable->setCellWidget(i, 1, makeObjectFeedback("ObjectFeedback"));
            break;

            case TTEXT_ADDRESS_PORT:
                cell1->setText(gMessages[TTEXT_ADDRESS_PORT]);
                mTable->setCellWidget(i, 1, makeAddressPort("AddressPort"));
            break;

            case TTEXT_ADDRESS_CODE:
                cell1->setText(gMessages[TTEXT_ADDRESS_CODE]);
                mTable->setCellWidget(i, 1, makeAddressCode("AddressCode"));
            break;

            case TTEXT_CHANNEL_PORT:
                cell1->setText(gMessages[TTEXT_CHANNEL_PORT]);
                mTable->setCellWidget(i, 1, makeChannelPort("ChannelPort"));
            break;

            case TTEXT_CHANNEL_CODE:
                cell1->setText(gMessages[TTEXT_CHANNEL_CODE]);
                mTable->setCellWidget(i, 1, makeChannelCode("ChannelCode"));
            break;

            case TTEXT_LEVEL_CONTROL_TYPE:
                cell1->setText(gMessages[TTEXT_LEVEL_CONTROL_TYPE]);
                mTable->setCellWidget(i, 1, makeLevelControlType("ObjectLevelControlType"));
            break;

            case TTEXT_LEVEL_PORT:
                cell1->setText(gMessages[TTEXT_LEVEL_PORT]);
                mTable->setCellWidget(i, 1, makeLevelPort("ObjectLevelPort"));
            break;

            case TTEXT_LEVEL_CODE:
                cell1->setText(gMessages[TTEXT_LEVEL_CODE]);
                mTable->setCellWidget(i, 1, makeLevelCode("ObjectLevelCode"));
            break;

            case TTEXT_LEVEL_CONTROL_VALUE:
                cell1->setText(gMessages[TTEXT_LEVEL_CONTROL_VALUE]);
                mTable->setCellWidget(i, 1, makeLevelControlValue("ObjectLevelControlValue"));
            break;

            case TTEXT_LEVEL_CONTROL_REPEAT_TIME:
                cell1->setText(gMessages[TTEXT_LEVEL_CONTROL_REPEAT_TIME]);
                mTable->setCellWidget(i, 1, makeControlRepeatTime("ObjectLevelControlRepeatTime"));
            break;

            case TTEXT_LEVEL_FUNCTION:
                cell1->setText(gMessages[TTEXT_LEVEL_FUNCTION]);
                mTable->setCellWidget(i, 1, makeLevelFunction("ObjectLevelFunction"));
            break;

            case TTEXT_RANGE_LOW:
                cell1->setText(gMessages[TTEXT_RANGE_LOW]);
                mTable->setCellWidget(i, 1, makeRangeLowHigh("ObjectRangeLow"));
            break;

            case TTEXT_RANGE_HIGH:
                cell1->setText(gMessages[TTEXT_RANGE_HIGH]);
                mTable->setCellWidget(i, 1, makeRangeLowHigh("ObjectRangeHigh"));
            break;

            case TTEXT_RANGE_DRAG_INCREMENT:
                cell1->setText(gMessages[TTEXT_RANGE_DRAG_INCREMENT]);
                mTable->setCellWidget(i, 1, makeRangeDragIncrement("ObjectRangeDragIncrement"));
            break;

            case TTEXT_RANGE_INVERTED:
                cell1->setText(gMessages[TTEXT_RANGE_INVERTED]);
                mTable->setCellWidget(i, 1, makeRangeInverted("ObjectRangeInverted"));
            break;

            case TTEXT_RANGE_TIME_UP:
                cell1->setText(gMessages[TTEXT_RANGE_TIME_UP]);
                mTable->setCellWidget(i, 1, makeRangeTimeUpDown("ObjectRangeTimeUp"));
            break;

            case TTEXT_RANGE_TIME_DOWN:
                cell1->setText(gMessages[TTEXT_RANGE_TIME_DOWN]);
                mTable->setCellWidget(i, 1, makeRangeTimeUpDown("ObjectRangeTimeDown"));
            break;

            case TTEXT_MAP_FIXED:
                cell1->setText(gMessages[TTEXT_MAP_FIXED]);
                mTable->setCellWidget(i, 1, makeMapFixed("ObjectMapFixed"));
            break;

            case TTEXT_MAP_ZOOM:
                cell1->setText(gMessages[TTEXT_MAP_ZOOM]);
                mTable->setCellWidget(i, 1, makeMapZoom("ObjectMapZoom"));
            break;

            case TTEXT_MAP_PROVIDER:
                cell1->setText(gMessages[TTEXT_MAP_PROVIDER]);
                mTable->setCellWidget(i, 1, makeMapProvider("ObjectMapProvider"));
            break;

            case TTEXT_MAP_LATITUDE:
                cell1->setText(gMessages[TTEXT_MAP_LATITUDE]);
                mTable->setCellWidget(i, 1, makeMapLat("ObjectMapLat"));
            break;

            case TTEXT_MAP_LONGITUDE:
                cell1->setText(gMessages[TTEXT_MAP_LONGITUDE]);
                mTable->setCellWidget(i, 1, makeMapLon("ObjectMapLat"));
            break;
        }

        mTable->setItem(i, 0, cell1);
    }

    mInitialized = true;
}

void TPropertiesProgramming::onCellActivated(int row, int col)
{
    DECL_TRACER("TPropertiesProgramming::onCellActivated(int row, int col)");

    Q_UNUSED(col);

    QWidget *w = mTable->cellWidget(row, 1);

    if (!w)
        return;

    w->setFocus(Qt::OtherFocusReason);
}

void TPropertiesProgramming::onComboObjectFeedback(const QString& text, const QVariant& data, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onComboObjectFeedback(const QString& text, const QVariant& data, const QString& name)");

    Q_UNUSED(text);
    Q_UNUSED(name);

    mActObject.fb = static_cast<ObjHandler::FEEDBACK_t>(data.toInt());

    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onSpinAddressPort(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onSpinAddressPort(int value, const QString& name)");

    Q_UNUSED(name);

    if (isAnyPage())
        mPage->ap = value;
    else
        mActObject.ap = value;

    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onSpinAddressCode(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onSpinAddressCode(int value, const QString& name)");

    Q_UNUSED(name);

    if (isAnyPage())
        mPage->ad = value;
    else
        mActObject.ad = value;

    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onSpinChannelPort(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onSpinChannelPort(int value, const QString& name)");

    Q_UNUSED(name);

    if (isAnyPage())
        mPage->cp = value;
    else
        mActObject.cp = value;

    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onSpinChannelCode(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onSpinChannelCode(int value, const QString& name)");

    Q_UNUSED(name);

    if (isAnyPage())
        mPage->ch = value;
    else
    {
        mActObject.ch = value;
        updateObject();
    }

    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onComboLevelControlType(const QString& text, const QVariant& data, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onComboLevelControlType(const QString& text, const QVariant& data, const QString& name)");

    Q_UNUSED(text);
    Q_UNUSED(name);

    mActObject.vt = data.toString();
    updateObject();
    setTable();
    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onSpinLevelPort(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onSpinLevelPort(int value, const QString& name)");

    Q_UNUSED(name);

    mActObject.lp = value;
    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onSpinLevelCode(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onSpinLevelCode(int value, const QString& name)");

    Q_UNUSED(name);

    mActObject.lv = value;
    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onSpinLevelControlValue(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onSpinLevelControlValue(int value, const QString& name)");

    Q_UNUSED(name);

    mActObject.va = value;
    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onSpinControlRepeatTime(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onSpinControlRepeatTime(int value, const QString& name)");

    Q_UNUSED(name);

    mActObject.rv = value;
    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onComboLevelFunction(const QString& text, const QVariant& data, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onComboLevelFunction(const QString& text, const QVariant& data, const QString& name)");

    Q_UNUSED(text);
    Q_UNUSED(name);

    mActObject.lf = data.toString();
    updateObject();
    setTable();
    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onSpinRangeLowHigh(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onSpinRangeLowHigh(int value, const QString& name)");

    if (name.endsWith("Low"))
        mActObject.rl = value;
    else
        mActObject.rh = value;

    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onSpinRangeDragIncrement(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onSpinRangeDragIncrement(int value, const QString& name)");

    Q_UNUSED(name);

    mActObject.rn = value;
    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onComboRangeInverted(const QString& text, const QVariant& data, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onComboRangeInverted(const QString& text, const QVariant& data, const QString& name)");

    Q_UNUSED(text);
    Q_UNUSED(name);

    mActObject.ri = data.toInt();
    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onSpinRangeTimeUpDown(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onSpinRangeTimeUpDown(int value, const QString& name)");

    if (mStype == STATE_BARGRAPH)
    {
        if (name.endsWith("Up"))
            mActObject.lu = value;
        else
            mActObject.ld = value;
    }
    else
    {
        if (name.endsWith("Up"))
            mActObject.ru = value;
        else
            mActObject.rd = value;
    }

    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onMapFixed(const QString& text, const QVariant& data, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onMapFixed(const QString& text, const QVariant& data, const QString& name)");

    Q_UNUSED(text);
    Q_UNUSED(name);

    mActObject.map_fixed = data.toInt();
    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
}

void TPropertiesProgramming::onMapZoom(int value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onMapZoom(int value, const QString& name)");

    Q_UNUSED(name);

    mActObject.map_zoom = value;
    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
    requestRedraw(mPage);
}

void TPropertiesProgramming::onMapProvider(const QString& text, const QVariant& data, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onMapProvider(const QString& text, const QVariant& data, const QString& name)");

    Q_UNUSED(text);
    Q_UNUSED(name);

    mActObject.map_provider = data.toInt();
    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
    requestRedraw(mPage);
}

void TPropertiesProgramming::onMapLat(double value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onMapLat(double value, const QString& name)");

    Q_UNUSED(name);

    mActObject.map_lat = value;
    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
    requestRedraw(mPage);
}

void TPropertiesProgramming::onMapLon(double value, const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::onMapLon(double value, const QString& name)");

    Q_UNUSED(name);

    mActObject.map_lon = value;
    updateObject();
    mChanged = true;
    markChanged(TBL_PROGRAM);
    requestRedraw(mPage);
}

TElementWidgetCombo *TPropertiesProgramming::makeObjectFeedback(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeObjectFeedback(const QString& name)");

    QStringList items = { "none", "channel", "inverted channel", "always on", "momentary" };
    QList<QVariant> data = { ObjHandler::FB_NONE, ObjHandler::FB_CHANNEL, ObjHandler::FB_INV_CHANNEL,
                           ObjHandler::FB_ALWAYS_ON, ObjHandler::FB_MOMENTARY};

    TElementWidgetCombo *combo = new TElementWidgetCombo(name, mTable);
    combo->addItems(items);
    combo->addData(data);

    if (mActObjectID >= 0 && mActObjectID < mPage->objects.size())
        combo->setCurrentIndex(mActObject.fb);

    connect(combo, &TElementWidgetCombo::selectionChanged, this, &TPropertiesProgramming::onComboObjectFeedback);
    return combo;
}

TElementSpinBox *TPropertiesProgramming::makeAddressPort(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeAddressPort(const QString& name)");

    int value = 0;

    if (name.startsWith("Page") || name.startsWith("Popup"))
        value = mPage->ap;
    else
        value = mActObject.ap;

    TElementSpinBox *spin = new TElementSpinBox(value, 0, 100, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onSpinAddressPort);
    return spin;
}

TElementSpinBox *TPropertiesProgramming::makeAddressCode(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeAddressCode(const QString& name)");

    int value = 0;

    if (name.startsWith("Page") || name.startsWith("Popup"))
        value = mPage->ad;
    else
        value = mActObject.ad;

    TElementSpinBox *spin = new TElementSpinBox(value, 0, 4000, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onSpinAddressCode);
    return spin;
}

TElementSpinBox *TPropertiesProgramming::makeChannelPort(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeChannelPort(const QString& name)");

    int value = 0;

    if (name.startsWith("Page") || name.startsWith("Popup"))
        value = mPage->cp;
    else
        value = mActObject.cp;

    TElementSpinBox *spin = new TElementSpinBox(value, 0, 100, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onSpinChannelPort);
    return spin;
}

TElementSpinBox *TPropertiesProgramming::makeChannelCode(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeChannelCode(const QString& name)");

    int value = 0;

    if (name.startsWith("Page") || name.startsWith("Popup"))
        value = mPage->ch;
    else
        value = mActObject.ch;

    TElementSpinBox *spin = new TElementSpinBox(value, 0, 4000, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onSpinChannelCode);
    return spin;
}

TElementWidgetCombo *TPropertiesProgramming::makeLevelControlType(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeLevelControlType(const QString& name)");

    QStringList items = { "none", "absolute", "relativ" };
    QList<QVariant> data = { "", "abs", "rel" };

    TElementWidgetCombo *combo = new TElementWidgetCombo(name, mTable);
    combo->addItems(items);
    combo->addData(data);
    connect(combo, &TElementWidgetCombo::selectionChanged, this, &TPropertiesProgramming::onComboLevelControlType);
    return combo;
}

TElementSpinBox *TPropertiesProgramming::makeLevelPort(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeLevelPort(const QString& name)");

    TElementSpinBox *spin = new TElementSpinBox(mActObject.lp, 0, 100, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onSpinLevelPort);
    return spin;
}

TElementSpinBox *TPropertiesProgramming::makeLevelCode(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeLevelCode(const QString& name)");

    TElementSpinBox *spin = new TElementSpinBox(mActObject.lv, 0, 4000, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onSpinLevelCode);
    return spin;
}

TElementSpinBox *TPropertiesProgramming::makeLevelControlValue(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeLevelControlValue(const QString& name)");

    TElementSpinBox *spin = new TElementSpinBox(mActObject.va, 0, 1000000, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onSpinLevelControlValue);
    return spin;
}

TElementSpinBox *TPropertiesProgramming::makeControlRepeatTime(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeControlRepeatTime(const QString& name)");

    TElementSpinBox *spin = new TElementSpinBox(mActObject.rv, 0, 10000, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onSpinControlRepeatTime);
    return spin;
}

TElementWidgetCombo *TPropertiesProgramming::makeLevelFunction(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeLevelFunction(const QString& name)");

    QStringList items = { tr("display only"), tr("active"), tr("active centering"), tr("drag"), tr("drag centering") };
    QList<QVariant> data = { "", "active", "active centering", "drag", "drag centering" };

    TElementWidgetCombo *combo = new TElementWidgetCombo(name, mTable);
    combo->addItems(items);
    combo->addData(data);
    connect(combo, &TElementWidgetCombo::selectionChanged, this, &TPropertiesProgramming::onComboLevelFunction);
    return combo;
}

TElementSpinBox *TPropertiesProgramming::makeRangeLowHigh(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeRangeLowHigh(const QString& name)");

    int value = 0;

    if (name.endsWith("Low"))
        value = mActObject.rl;
    else
        value = mActObject.rh;

    TElementSpinBox *spin = new TElementSpinBox(value, 0, 1000, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onSpinRangeLowHigh);
    return spin;
}

TElementSpinBox *TPropertiesProgramming::makeRangeDragIncrement(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeRangeDragIncrement(const QString& name)");

    TElementSpinBox *spin = new TElementSpinBox(mActObject.rn, 0, 100, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onSpinRangeDragIncrement);
    return spin;
}

TElementWidgetCombo *TPropertiesProgramming::makeRangeInverted(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeRangeInverted(const QString& name)");

    QStringList items = { tr("no"), tr("yes") };
    QList<QVariant> data = { 0, 1 };

    TElementWidgetCombo *combo = new TElementWidgetCombo(name, mTable);
    combo->addItems(items);
    combo->addData(data);
    combo->setCurrentIndex(mActObject.ri);
    connect(combo, &TElementWidgetCombo::selectionChanged, this, &TPropertiesProgramming::onComboRangeInverted);
    return combo;
}

TElementSpinBox *TPropertiesProgramming::makeRangeTimeUpDown(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeRangeTimeUpDown(const QString& name)");

    int value = 0;

    if (mStype == STATE_BARGRAPH)
    {
        if (name.endsWith("Up"))
            value = mActObject.lu;
        else
            value = mActObject.ld;
    }
    else
    {
        if (name.endsWith("Up"))
            value = mActObject.ru;
        else
            value = mActObject.rd;
    }

    TElementSpinBox *spin = new TElementSpinBox(value, 0, 10000, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onSpinRangeTimeUpDown);
    return spin;
}

TElementWidgetCombo *TPropertiesProgramming::makeMapFixed(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeMapFixed(const QString& name)");

    QStringList items = { tr("no"), tr("yes") };
    QList<QVariant> data = { 0, 1 };

    TElementWidgetCombo *combo = new TElementWidgetCombo(name, mTable);
    combo->addItems(items);
    combo->addData(data);
    combo->setCurrentIndex(mActObject.map_fixed);
    connect(combo, &TElementWidgetCombo::selectionChanged, this, &TPropertiesProgramming::onMapFixed);
    return combo;
}

TElementSpinBox *TPropertiesProgramming::makeMapZoom(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeMapZoom(const QString& name)");

    TElementSpinBox *spin = new TElementSpinBox(mActObject.map_zoom, 1, 19, name, mTable);
    connect(spin, &TElementSpinBox::valueChanged, this, &TPropertiesProgramming::onMapZoom);
    return spin;
}

TElementWidgetCombo *TPropertiesProgramming::makeMapProvider(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeMapProvider(const QString& name)");

    QStringList items = { tr("Google"), tr("Open Streetmap") };
    QList<QVariant> data = { 1, 2 };

    TElementWidgetCombo *combo = new TElementWidgetCombo(name, mTable);
    combo->addItems(items);
    combo->addData(data);
    combo->setCurrentIndex(mActObject.map_fixed);
    connect(combo, &TElementWidgetCombo::selectionChanged, this, &TPropertiesProgramming::onMapProvider);
    return combo;
}

TElementSpinBoxDouble *TPropertiesProgramming::makeMapLat(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeMapLat(const QString& name)");

    TElementSpinBoxDouble *spin = new TElementSpinBoxDouble(mActObject.map_lat, -90.0, 90.0, name, mTable);
    spin->setDecimals(6);
    connect(spin, &TElementSpinBoxDouble::valueChanged, this, &TPropertiesProgramming::onMapLat);
    return spin;
}

TElementSpinBoxDouble *TPropertiesProgramming::makeMapLon(const QString& name)
{
    DECL_TRACER("TPropertiesProgramming::makeMapLon(const QString& name)");

    TElementSpinBoxDouble *spin = new TElementSpinBoxDouble(mActObject.map_lon, -180.0, 180.0, name, mTable);
    spin->setDecimals(6);
    connect(spin, &TElementSpinBoxDouble::valueChanged, this, &TPropertiesProgramming::onMapLon);
    return spin;
}

bool TPropertiesProgramming::isAnyPage()
{
    DECL_TRACER("TPropertiesProgramming::isAnyPage()");

    if (mStype == STATE_PAGE || mStype == STATE_POPUP || mStype == STATE_SUBPAGE)
        return true;

    return false;
}


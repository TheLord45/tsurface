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
#include "tresizablewidget.h"
#include "tworkspacehandler.h"
#include "tcanvaswidget.h"
#include "terror.h"

TWorkSpaceHandler *TWorkSpaceHandler::mCurrent{nullptr};

TWorkSpaceHandler::TWorkSpaceHandler()
    : TPageTree(nullptr, nullptr),
      TPropertiesGeneral(nullptr),
      TPropertiesStates(nullptr)
{
    DECL_TRACER("TWorkSpaceHandler::TWorkSpaceHandler()");
}

TWorkSpaceHandler::TWorkSpaceHandler(QTreeView *tree, QTableWidget *general, QTableWidget *prog, QTreeWidget *states, QTableWidget *events, QWidget *parent)
    : TPageTree(tree, parent),
      TPropertiesGeneral(general),
      TPropertiesProgramming(prog),
      TPropertiesStates(states),
      TPropertiesEvents(events)
{
    DECL_TRACER("TWorkSpaceHandler::TWorkSpaceHandler(QTreeView *tree, QTableWidget *general, QTableWidget *prog, QTreeWidget *states, QWidget *parent)");

    TPropertiesGeneral::setParent(parent);
    TPropertiesProgramming::setParent(parent);
    TPropertiesStates::setParent(parent);
    TPropertiesEvents::setParent(parent);
}

TWorkSpaceHandler::~TWorkSpaceHandler()
{
    DECL_TRACER("TWorkSpaceHandler::~TWorkSpaceHandler()");
}

TWorkSpaceHandler& TWorkSpaceHandler::Current()
{
//    DECL_TRACER("TWorkSpaceHandler::Current()");

    if (!mCurrent)
        mCurrent = new TWorkSpaceHandler(nullptr, nullptr, nullptr, nullptr, nullptr);

    return *mCurrent;
}

TWorkSpaceHandler& TWorkSpaceHandler::Current(QTreeView *tree, QTableWidget *general, QTableWidget *prog, QTreeWidget *states, QTableWidget *events, QWidget *parent)
{
    DECL_TRACER("TWorkSpaceHandler::Current(QTreeView *tree, QTableWidget *general, QTableWidget *prog, QTreeWidget *states, QTableWidgets *events, QWidget *parent)");

    if (!mCurrent)
        mCurrent = new TWorkSpaceHandler(tree, general, prog, states, events, parent);

    return *mCurrent;
}

void TWorkSpaceHandler::setParent(QWidget *widget)
{
    DECL_TRACER("TWorkSpaceHandler::setParent(QWidget *widget)");

    mParent = widget;
    TPageTree::setParent(widget);
    TPropertiesGeneral::setParent(widget);
    TPropertiesProgramming::setParent(widget);
    TPropertiesStates::setParent(widget);
}

void TWorkSpaceHandler::setWorkspacePagesWidget(QTreeView *tree)
{
    DECL_TRACER("TWorkSpaceHandler::setWorkspacePagesWidget(QTreeView *tree)");

    TPageTree::setTreeView(tree);
}

void TWorkSpaceHandler::setPropertiesGeneralWidget(QTableWidget *widget)
{
    DECL_TRACER("TWorkSpaceHandler::setPropertiesGeneralWidget(QTableWidget *widget)");

    TPropertiesGeneral::setWidget(widget);
}

bool TWorkSpaceHandler::isChanged()
{
    DECL_TRACER("TWorkSpaceHandler::isChanged()");

    if (TPropertiesGeneral::isChanged() || TPropertiesProgramming::isChanged() ||
        TPropertiesStates::isChanged() || TPropertiesEvents::isChanged())
        return true;

    return false;
}

void TWorkSpaceHandler::resetChanged()
{
    DECL_TRACER("TWorkSpaceHandler::resetChanged()");

    TPropertiesGeneral::setNotChanged();
    TPropertiesProgramming::setNotChanged();
    TPropertiesStates::setNotChanged();
    TPropertiesEvents::setNotChanged();
}

void TWorkSpaceHandler::setStateType(STATE_TYPE state)
{
    DECL_TRACER("TWorkSpaceHandler::setStateType(STATE_TYPE state)");

    mStateType = state;
    TPropertiesGeneral::setTable(state);
    TPropertiesProgramming::setTable(state);
    TPropertiesStates::setState(state);
    TPropertiesEvents::setState(state);
}

void TWorkSpaceHandler::setObjectGeometry(int pageID, int bi, const QRect& geom)
{
    DECL_TRACER("TWorkSpaceHandler::setObjectGeometry(int bi, const QRect& geom)");

    Q_UNUSED(pageID);

    if (bi > 0)
        TPropertiesGeneral::setGeometryButton(bi, geom, true);
    else
        TPropertiesGeneral::setGeometryPopup(geom, true);

    TPropertiesGeneral::update();
}

void TWorkSpaceHandler::setActualObject(TObjectHandler *object, int index)
{
    DECL_TRACER("TWorkSpaceHandler::setActualObject(TObjectHandler *object, int index)");

    MSG_DEBUG("Setting object " << index << ", Have object: " << (object != nullptr ? "YES" : "NO"));
    mObject = object;
    mObjectIndex = index;

    if (!mObject)
        return;

    TPropertiesGeneral::setGeneralObjectID(index);
    TPropertiesProgramming::setObject(index);
    TPropertiesStates::setObject(object, index);
    TPropertiesEvents::setObjectIndex(index);
}

void TWorkSpaceHandler::WshClear()
{
    DECL_TRACER("TWorkSpaceHandler::WshClear()");

    if (mCurrent)
        delete mCurrent;

    mCurrent = nullptr;
}

void TWorkSpaceHandler::reset()
{
    DECL_TRACER("TWorkSpaceHandler::reset()");

    TPropertiesGeneral::clear();
    TPropertiesProgramming::clear();
    TPropertiesStates::clear();
    TPropertiesEvents::reset();
}
void TWorkSpaceHandler::setPage(const QString& name)
{
    DECL_TRACER("TWorkSpaceHandler::setPage(const QString& name)");

    Page::PAGE_t *page = TPageHandler::Current().getPage(name);
    setPage(page->pageID, false, page);
}

void TWorkSpaceHandler::setPage(int id, bool load, Page::PAGE_t *rpage)
{
    DECL_TRACER("TWorkSpaceHandler::setPage(int id, bool load, const Page::PAGE_t *rpage)");

    Page::PAGE_t *page = rpage;

    if (load)
        page = TPageHandler::Current().getPage(id);

    if (!page)
        return;

    STATE_TYPE st = STATE_PAGE;
    mObjectIndex = -1;

    if (page->baseObject.widget && page->baseObject.widget->hasSelected())
    {
        QList<TResizableWidget *> list = page->baseObject.widget->getAllSelectedWidgets();

        if (list.size() == 1)
        {
            mObject = TPageHandler::Current().getObjectHandler(page->pageID, list[0]->getId());
            int idx = 0;
            QList<TObjectHandler *>::Iterator iter;

            for (iter = page->objects.begin(); iter != page->objects.end(); ++iter)
            {
                TObjectHandler *o = *iter;

                if (o->getObject().bi == mObject->getButtonIndex())
                {
                    mObjectIndex = idx;
                    break;
                }
            }
        }
    }

    setGeneralPage(page, STATE_PAGE, mObjectIndex);
    TPropertiesProgramming::setPage(page);
    TPropertiesStates::setPage(page);
    TPropertiesEvents::setPage(page, mObjectIndex);
}

void TWorkSpaceHandler::setPopup(const QString& name)
{
    DECL_TRACER("TWorkSpaceHandler::setPopup(const QString& name)");

    Page::PAGE_t *page = TPageHandler::Current().getPage(name);

    if (!page)
        return;

    setPopup(page->pageID, false, page);
}

void TWorkSpaceHandler::setPopup(int id, bool load, Page::PAGE_t *rpage)
{
    DECL_TRACER("TWorkSpaceHandler::setPopup(int id, bool load, Page::PAGE_t& rpage)");

    Page::PAGE_t *page = rpage;

    if (load)
        page = TPageHandler::Current().getPage(id);

    if (!page)
        return;

    setGeneralPage(page, STATE_POPUP);
    TPropertiesProgramming::setPage(page);
    TPropertiesStates::setPage(page);
    TPropertiesEvents::setPage(page);
}

void TWorkSpaceHandler::setAllProperties(Page::PAGE_t *page, STATE_TYPE stype, int objectID)
{
    DECL_TRACER("TWorkSpaceHandler::setAllProperties(Page::PAGE_t *page, STATE_TYPE stype, int objectID)");

    if (!page || page->pageID <= 0)
        return;

    STATE_TYPE st = stype;

    if (stype == STATE_UNKNOWN)
    {
        if (page->popupType == Page::PT_PAGE)
            st = STATE_PAGE;
        else if (page->popupType == Page::PT_POPUP)
            st = STATE_POPUP;
        else if (page->popupType == Page::PT_SUBPAGE)
            st = STATE_SUBPAGE;
    }

    setGeneralPage(page, st, objectID);             // General properties

    if (st == STATE_PAGE || st == STATE_POPUP || st == STATE_SUBPAGE)
    {
        TPropertiesProgramming::setPage(page);       // Programming properties
        TPropertiesStates::setPage(page);            // State properties
        TPropertiesEvents::setPage(page);
    }

    if (objectID >= 0 && objectID < page->objects.size())
    {
        TPropertiesProgramming::setObject(objectID);        // Programming properties objects
        TPropertiesStates::setActualObject(objectID, st);   // State properties objects
        TPropertiesEvents::setObjectIndex(objectID);        // Event properties objects
        TPropertiesEvents::setState(st);
    }
}

void TWorkSpaceHandler::pageTypeChanged(Page::PAGE_TYPE ptype, int pageID)
{
    DECL_TRACER("TWorkSpaceHandler::pageTypeChanged(Page::PAGE_TYPE ptype, int pageID)");

    TPageTree::setPageType(ptype, pageID, "");
    TPropertiesProgramming::setTable(ptype == Page::PT_SUBPAGE ? STATE_SUBPAGE : STATE_POPUP);
}

void TWorkSpaceHandler::objectTypeChanged(ObjHandler::BUTTONTYPE btype, int index)
{
    DECL_TRACER("TWorkSpaceHandler::objectTypeChanged(ObjHandler::BUTTONTYPE btype, int index)");

    TPropertiesProgramming::setObjectType(btype, index);
    TPropertiesStates::setObjectType(btype, index);
}

void TWorkSpaceHandler::pageNameChanged(int id, const QString& name)
{
    DECL_TRACER("TWorkSpaceHandler::onPageNameChanged(int id, const QString& name)");

    if (id >= 1 && id < 500)
        TPageTree::updatePageName(id, name);
    else if (id >= 500 && id < 1000)
        TPageTree::updatePopupName(id, name);

    TPageHandler::Current().changePageName(id, name);
}

void TWorkSpaceHandler::setPosition(const QRect& rect, Page::PAGE_t page, int idx, STATE_TYPE stype)
{
    DECL_TRACER("TWorkSpaceHandler::setPosition(const QRect& rect, Page::PAGE_t page, int idx, STATE_TYPE stype)");

    if (stype == STATE_BUTTON || stype == STATE_MAP)
    {
        if (!page.baseObject.widget)
            return;

        TResizableWidget *w = page.baseObject.widget->getWidget(idx);

        if (!w)
            return;

        MSG_DEBUG("Position: " << rect.x() << ", " << rect.y() << ", Size: " << rect.width() << " x " << rect.height());
        QSignalBlocker sigBlock(w);
        w->setGeometry(rect);
    }
    else if (stype == STATE_POPUP && page.popupType == Page::PT_POPUP)
    {
        // TODO: Find out if the popup is visible as part of the page.
        //       If so set it's position accordingly
    }
}

void TWorkSpaceHandler::saveChangedData(Page::PAGE_t *page, PROPERTIES_t prop)
{
    DECL_TRACER("TWorkSpaceHandler::saveChangedData(Page::PAGE_t *page, PROPERTIES_t prop)");

    if (!page)
        return;

    Page::PAGE_t *pg = TPageHandler::Current().getPage(page->pageID);

    switch(prop)
    {
        case TBL_GENERAL:
        {
            pg->popupType = page->popupType;
            pg->name = page->name;
            pg->description = page->description;
            pg->left = page->left;
            pg->top = page->top;
            pg->width = page->width;
            pg->height = page->height;
            pg->resetPos = page->resetPos;
            pg->group = page->group;
            pg->timeout = page->timeout;
            pg->modal = page->modal;
            pg->showEffect = page->showEffect;
            pg->hideEffect = page->hideEffect;
            pg->collapseDirection = page->collapseDirection;

            int index = TPropertiesGeneral::getActObjectIndex();
            ObjHandler::TOBJECT_t obj = TPropertiesGeneral::getActObject();

            if (index >= 0 && index < pg->objects.size())
                pg->objects[index]->setObject(obj);
        }
        break;

        case TBL_PROGRAM:
            pg->ap = page->ap;
            pg->ad = page->ap;
            pg->cp = page->cp;
            pg->ch = page->ch;
            pg->objects = page->objects;
        break;

        case TBL_STATES:
            pg->srPage = page->srPage;
            pg->objects = page->objects;
        break;

        default:
            return;
    }

    _markDirty();
}

void TWorkSpaceHandler::markChanged(const PROPERTIES_t prop)
{
    DECL_TRACER("TWorkSpaceHandler::markChanged(cont PROPERTIES_t prop)");

    if (_markDirty)
        _markDirty();

    // Inform all the properties about the change. They must reload the object, if they use one.
    switch(prop)
    {
        case TBL_GENERAL:   TPropertiesGeneral::update(); break;
        case TBL_STATES:    TPropertiesStates::update(); break;
        case TBL_PROGRAM:   TPropertiesProgramming::update(); break;
        case TBL_EVENTS:    TPropertiesEvents::update(); break;

        default:
        break;
    }
}

ObjHandler::TOBJECT_t TWorkSpaceHandler::getActualObject(const Page::PAGE_t& page)
{
    DECL_TRACER("TWorkSpaceHandler::getActualObject(const Page::PAGE_t& page)");

    if (mObject && mObject->getObjectWidget() == page.baseObject.widget)
        return mObject->getObject();

    if (!page.baseObject.widget)
        return ObjHandler::TOBJECT_t();

    TResizableWidget *widget = page.baseObject.widget->currentSelectedWidget();

    if (!widget || page.pageID != widget->getPageId())
        return ObjHandler::TOBJECT_t();

    int bi = widget->getId();

    for (TObjectHandler *obj : page.objects)
    {
        if (obj->getButtonIndex() == bi)
            return obj->getObject();
    }

    return ObjHandler::TOBJECT_t();
}

void TWorkSpaceHandler::requestRedraw(Page::PAGE_t *page)
{
    DECL_TRACER("TWorkSpaceHandler::requestRedraw(Page::PAGE_t *page)");

    if (_requestDraw)
        _requestDraw(page);
}

void TWorkSpaceHandler::requestRedrawObject(const ObjHandler::TOBJECT_t& object, int pageID, int instance)
{
    DECL_TRACER("TWorkSpaceHandler::requestRedrawObject(const ObjHandler::TOBJECT_t& object, int pageID, int instance)");

    if (_requestDrawObject)
        _requestDrawObject(object, pageID, instance);
}

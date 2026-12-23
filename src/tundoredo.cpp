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
#include <cstring>

#include "tundoredo.h"
#include "terror.h"

using std::vector;
using std::next;

TUndoRedo::TUndoRedo(QObject *parent)
    : QObject(parent)
{
    DECL_TRACER("TUndoRedo::TUndoRedo()");
}

TUndoRedo::~TUndoRedo()
{
    DECL_TRACER("TUndoRedo::~TUndoRedo()");

    vector<Stack_t>::iterator iter;

    for (iter = mStackUndo.begin(); iter != mStackUndo.end(); ++iter)
    {
        if (iter->data)
            delete[] iter->data;
    }

    for (iter = mStackRedo.begin(); iter != mStackRedo.end(); ++iter)
    {
        if (iter->data)
            delete[] iter->data;
    }
}

/**
 * @brief TUndoRedo::pushUndo
 *
 * The method takes some data marked with either a \b tag or \b ur, or both of
 * them. The data is saved on an internal stack.
 *
 * @param tag   A name for the data.
 * @param ur    A type definition for the data.
 * @param data  A pointer to the data.
 * @param size  The size of the data.
 */
void TUndoRedo::pushUndo(const QString &tag, const UR_t ur, const void *data, size_t size)
{
    DECL_TRACER("TUndoRedo::pushUndo(const QString &tag, const UR_t ur, void *data, size_t size)");

    push(true, tag, ur, data, size);
}

void TUndoRedo::pushRedo(const QString &tag, const UR_t ur, const void *data, size_t size)
{
    DECL_TRACER("TUndoRedo::pushRedo(const QString &tag, const UR_t ur, void *data, size_t size)");

    push(false, tag, ur, data, size);
}

void TUndoRedo::push(bool udo, const QString &tag, const UR_t ur, const void *data, size_t size)
{
    DECL_TRACER("TUndoRedo::push(bool udo, const QString &tag, const UR_t ur, void *data, size_t size)");

    if (!data || !size || (tag.isEmpty() && ur == UR_INVALID))
        return;

    Stack_t st;
    st.tag = tag;
    st.ur = ur;
    st.size = size;

    if (data)
    {
        st.data = new unsigned char[size+1];
        memcpy(st.data, data, size);
    }

    if (udo)
    {
        mStackUndo.push_back(st);
        emit undoObjects(mStackUndo.size());
    }
    else
    {
        mStackRedo.push_back(st);
        emit redoObjects(mStackRedo.size());
    }
}

/**
 * @brief TUndoRedo::popUndo
 *
 * Searches for the wanted data on the internal stack. If it finds the data,
 * it allocates memory and copies the data into the allocated space. Then it
 * returns a pointer to allocated space.
 *
 * @param tag   A name for the data.
 * @param ur    A type definition of the data.
 * @return On success return a pointer to the data. Otherwise \b nullptr is
 * returned.
 */
void *TUndoRedo::popUndo(const QString &tag, const UR_t ur, size_t *size)
{
    DECL_TRACER("TUndoRedo::popUndo(const QString &tag, const UR_t ur, size_t *size)");

    return pop(true, tag, ur, size);
}

void *TUndoRedo::popRedo(const QString &tag, const UR_t ur, size_t *size)
{
    DECL_TRACER("TUndoRedo::popRedo(const QString &tag, const UR_t ur, size_t *size)");

    return pop(false, tag, ur, size);
}

void *TUndoRedo::pop(bool udo, const QString &tag, const UR_t ur, size_t *size)
{
    DECL_TRACER("TUndoRedo::pop(bool udo, const QString &tag, const UR_t ur, size_t *size)");

    unsigned char *data = nullptr;
    vector<Stack_t>::reverse_iterator iter;

    if (udo)
    {
        for (iter = mStackUndo.rbegin(); iter != mStackUndo.rend(); ++iter)
        {
            if (iter->tag == tag && iter->ur == ur)
            {
                data = iter->data;

                if (size)
                    *size = iter->size;

                pushRedo(iter->tag, iter->ur, iter->data, iter->size);
                mStackUndo.erase(next(iter).base());
                emit undoObjects(mStackUndo.size());
                emit redoObjects(mStackRedo.size());
                break;
            }
        }
    }
    else
    {
        for (iter = mStackRedo.rbegin(); iter != mStackRedo.rend(); ++iter)
        {
            if (iter->tag == tag && iter->ur == ur)
            {
                data = iter->data;

                if (size)
                    *size = iter->size;

                mStackRedo.erase(next(iter).base());
                emit redoObjects(mStackRedo.size());
                break;
            }
        }
    }

    return data;
}

int TUndoRedo::getFirstUndo(const QString& tag, UR_t *ur)
{
    DECL_TRACER("TUndoRedo::getFirstUndo(const QString& tag, UR_t *ur)");

    return getFirst(true, tag, ur);
}

int TUndoRedo::getFirstRedo(const QString& tag, UR_t *ur)
{
    DECL_TRACER("TUndoRedo::getFirstRedo(const QString& tag, UR_t *ur)");

    return getFirst(false, tag, ur);
}

int TUndoRedo::getFirst(int udo, const QString& tag, UR_t *ur)
{
    DECL_TRACER("TUndoRedo::getFirst(int udo, const QString& tag, UR_t *ur)");

    vector<Stack_t>::reverse_iterator iter;

    if (udo)
    {
        size_t idx = mStackUndo.size();

        for (iter = mStackUndo.rbegin(); iter != mStackUndo.rend(); ++iter)
        {
            if (iter->tag == tag)
            {
                if (ur)
                    *ur = iter->ur;

                return idx;
            }

            idx--;
        }
    }
    else
    {
        size_t idx = mStackRedo.size();

        for (iter = mStackRedo.rbegin(); iter != mStackRedo.rend(); ++iter)
        {
            if (iter->tag == tag)
            {
                if (ur)
                    *ur = iter->ur;

                return idx;
            }
        }

        idx--;
    }

    return -1;
}

int TUndoRedo::getNextUndo(const QString &tag, int handle, UR_t *ur)
{
    DECL_TRACER("TUndoRedo::getNextUndo(const QString &tag, int handle, UR_t *ur)");

    return getNext(true, tag, handle, ur);
}

int TUndoRedo::getNextRedo(const QString &tag, int handle, UR_t *ur)
{
    DECL_TRACER("TUndoRedo::getNextRedo(const QString &tag, int handle, UR_t *ur)");

    return getNext(false, tag, handle, ur);
}

int TUndoRedo::getNext(int udo, const QString &tag, int handle, UR_t *ur)
{
    DECL_TRACER("TUndoRedo::getNext(int udo, const QString &tag, int handle, UR_t *ur)");

    vector<Stack_t>::reverse_iterator iter;

    if (udo)
    {
        size_t idx = mStackUndo.size();

        for (iter = mStackUndo.rbegin(); iter != mStackUndo.rend(); ++iter)
        {
            if (idx < handle && iter->tag == tag)
            {
                if (ur)
                    *ur = iter->ur;

                return idx;
            }

            idx--;
        }
    }
    else
    {
        size_t idx = mStackRedo.size();

        for (iter = mStackRedo.rbegin(); iter != mStackRedo.rend(); ++iter)
        {
            if (idx < handle && iter->tag == tag)
            {
                if (ur)
                    *ur = iter->ur;

                return idx;
            }

            idx--;
        }
    }

    return -1;
}

bool TUndoRedo::haveTagUndo(const QString &tag)
{
    DECL_TRACER("TUndoRedo::haveTagUndo(const QString &tag)");

    return haveTag(true, tag);
}

bool TUndoRedo::haveTagRedo(const QString &tag)
{
    DECL_TRACER("TUndoRedo::haveTagRedo(const QString &tag)");

    return haveTag(false, tag);
}

bool TUndoRedo::haveTag(bool udo, const QString &tag)
{
    DECL_TRACER("TUndoRedo::haveTag(bool udo, const QString &tag)");

    vector<Stack_t>::iterator iter;

    if (udo)
    {
        for (iter = mStackUndo.begin(); iter != mStackUndo.end(); ++iter)
        {
            if (iter->tag == tag)
                return true;
        }
    }
    else
    {
        for (iter = mStackRedo.begin(); iter != mStackRedo.end(); ++iter)
        {
            if (iter->tag == tag)
                return true;
        }
    }

    return false;
}

bool TUndoRedo::haveURUndo(const UR_t ur)
{
    DECL_TRACER("TUndoRedo::haveURUndo(const UR_t ur)");

    return haveUR(true, ur);
}

bool TUndoRedo::haveURRedo(const UR_t ur)
{
    DECL_TRACER("TUndoRedo::haveURRedo(const UR_t ur)");

    return haveUR(false, ur);
}

bool TUndoRedo::haveUR(bool udo, const UR_t ur)
{
    DECL_TRACER("TUndoRedo::haveUR(bool udo, const UR_t ur)");

    vector<Stack_t>::iterator iter;

    if (udo)
    {
        for (iter = mStackUndo.begin(); iter != mStackUndo.end(); ++iter)
        {
            if (iter->ur == ur)
                return true;
        }
    }
    else
    {
        for (iter = mStackRedo.begin(); iter != mStackRedo.end(); ++iter)
        {
            if (iter->ur == ur)
                return true;
        }
    }

    return false;
}

bool TUndoRedo::haveUndo(const QString &tag, const UR_t ur)
{
    DECL_TRACER("TUndoRedo::haveUndo(const QString &tag, const UR_t ur)");

    return have(true, tag, ur);
}

bool TUndoRedo::haveRedo(const QString &tag, const UR_t ur)
{
    DECL_TRACER("TUndoRedo::haveRedo(const QString &tag, const UR_t ur)");

    return have(false, tag, ur);
}

bool TUndoRedo::have(bool udo, const QString &tag, const UR_t ur)
{
    DECL_TRACER("TUndo::have(bool udo, const QString &tag, const UR_t ur)");

    vector<Stack_t>::iterator iter;

    if (udo)
    {
        for (iter = mStackUndo.begin(); iter != mStackUndo.end(); ++iter)
        {
            if (iter->tag == tag && iter->ur == ur)
                return true;
        }
    }
    else
    {
        for (iter = mStackRedo.begin(); iter != mStackRedo.end(); ++iter)
        {
            if (iter->tag == tag && iter->ur == ur)
                return true;
        }
    }

    return false;
}

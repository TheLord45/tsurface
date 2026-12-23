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
#ifndef TUNDOREDO_H
#define TUNDOREDO_H

#include <QString>
#include <QObject>

#include <vector>

typedef enum UR_t
{
    UR_INVALID,
    UR_DROPGROUPNAME_ADD,
    UR_DROPGROUPNAME_RENAME,
    UR_DROPGROUPNAME_DELETE,
    UR_DROPGROUPSTRUCT,
    UR_DRTM,
    UR_DRGM
}UR_t;

// TODO: Add a callback to inform caller about availability of entries.

class TUndoRedo : public QObject
{
    Q_OBJECT;

    public:
        explicit TUndoRedo(QObject *parent=nullptr);
        ~TUndoRedo();

        void pushUndo(const QString &tag, const UR_t ur, const void *data, size_t size);
        void *popUndo(const QString &tag, const UR_t ur, size_t *size);
        int getFirstUndo(const QString &tag, UR_t *ur);
        int getNextUndo(const QString &tag, int handle, UR_t *ur);

        bool haveTagUndo(const QString &tag);
        bool haveURUndo(const UR_t ur);
        bool haveUndo(const QString &tag, const UR_t ur);

        void pushRedo(const QString &tag, const UR_t ur, const void *data, size_t size);
        void *popRedo(const QString &tag, const UR_t ur, size_t *size);
        int getFirstRedo(const QString &tag, UR_t *ur);
        int getNextRedo(const QString &tag, int handle, UR_t *ur);

        bool haveTagRedo(const QString &tag);
        bool haveURRedo(const UR_t ur);
        bool haveRedo(const QString &tag, const UR_t ur);

    signals:
        void undoObjects(int number);
        void redoObjects(int number);

    protected:
        typedef struct Stack_t
        {
            QString tag;
            UR_t ur{UR_INVALID};
            size_t size{0};
            unsigned char *data{nullptr};
        }Stack_t;

        void push(bool udo, const QString &tag, const UR_t ur, const void *data, size_t size);
        void *pop(bool udo, const QString &tag, const UR_t ur, size_t *size);
        int getFirst(int udo, const QString &tag, UR_t *ur);
        int getNext(int udo, const QString &tag, int handle, UR_t *ur);

        bool haveTag(bool udo, const QString &tag);
        bool haveUR(bool udo, const UR_t ur);
        bool have(bool udo, const QString &tag, const UR_t ur);

    private:
        std::vector<Stack_t> mStackUndo;
        std::vector<Stack_t> mStackRedo;
};

#endif // TUNDOREDO_H

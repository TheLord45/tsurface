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
#ifndef TDROPTARGETDIALOG_H
#define TDROPTARGETDIALOG_H

#include <QDialog>

#include "tconfmain.h"

class QStandardItemModel;
class QItemSelection;
class TUndoRedo;

namespace Ui {
    class TDropTargetDialog;
}

class TDropTargetDialog : public QDialog
{
        Q_OBJECT

    public:
        explicit TDropTargetDialog(QWidget *parent = nullptr);
        ~TDropTargetDialog();

    protected:
        void onSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);
        void onUndoObjects(int number);
        void onRedoObjects(int number);

    private slots:
        void on_listViewDropTargets_clicked(const QModelIndex &index);
        void on_pushButtonNew_clicked();
        void on_pushButtonDelete_clicked();
        void on_pushButtonRename_clicked();
        void on_pushButtonUndo_clicked();
        void on_pushButtonRedo_clicked();
        void on_tableViewMemberButtons_clicked(const QModelIndex &index);
        void on_tableViewAvailableTargetButtons_clicked(const QModelIndex &index);
        void on_tableViewDraggableButtons_clicked(const QModelIndex &index);
        void on_toolButtonMoveUp_clicked();
        void on_toolButtonMoveDown_clicked();

    private:
        void init();
        void fillMemberButtons(QList<ConfigMain::DGITEMS_t> &list);
        void fillAvailableTargets(const QString &group);
        void fillDraggableButtons(const QString &group);
        bool doExist(const QString &name);
        int nextID();
        QString getSelectedGroupName();
        void update(const QString &group);
        int getGroupIndex();
        void addGroup(const QString &name);
        void renameGroup(const QString& old, const QString &name);

        Ui::TDropTargetDialog *ui;

        bool mInitialized{false};
        QString mActGroup;
        QStandardItemModel *mModel{nullptr};        // listViewDropTargets
        QStandardItemModel *mMbModel{nullptr};      // tableViewMemberButtons
        QStandardItemModel *mAtModel{nullptr};      // tableViewAvailableTargetButtons
        QStandardItemModel *mDbModel{nullptr};      // tableViewDraggableButtons
        int mMbTableSelected{-1};
        int mAtTableSelected{-1};

        QList<ConfigMain::DROPGROUPS_t> mGroups;
        TUndoRedo *mUr{nullptr};
};

#endif // TDROPTARGETDIALOG_H

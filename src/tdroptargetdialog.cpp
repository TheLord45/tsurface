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
#include <QStandardItemModel>
#include <QInputDialog>
#include <qitemselectionmodel.h>
#include <qtpreprocessorsupport.h>

#include "tdroptargetdialog.h"
#include "tconfmain.h"
#include "tmaps.h"
#include "ui_tdroptargetdialog.h"
#include "terror.h"

TDropTargetDialog::TDropTargetDialog(QWidget *parent)
    : QDialog(parent),
      ui(new Ui::TDropTargetDialog)
{
    DECL_TRACER("TDropTargetDialog::TDropTargetDialog(QWidget *parent)");

    ui->setupUi(this);

    mModel = new QStandardItemModel(this);
    mGroups = TConfMain::Current().getDropGroups();

    for (int i = 0; i < mGroups.size(); ++i)
    {
        QStandardItem *item = new QStandardItem(mGroups[i].name);
        mModel->appendRow(item);
    }

    ui->listViewDropTargets->setModel(mModel);
    QItemSelectionModel *model = ui->listViewDropTargets->selectionModel();

    if (model)
        connect(model, &QItemSelectionModel::selectionChanged, this, &TDropTargetDialog::onSelectionChanged);
}

TDropTargetDialog::~TDropTargetDialog()
{
    DECL_TRACER("TDropTargetDialog::~TDropTargetDialog()");

    delete ui;
}

void TDropTargetDialog::onSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected)
{
    DECL_TRACER("TDropTargetDialog::onSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected)");

    Q_UNUSED(deselected);
    ui->pushButtonDelete->setEnabled(!selected.empty());
    ui->pushButtonRename->setEnabled(!selected.empty());
}

void TDropTargetDialog::on_listViewDropTargets_clicked(const QModelIndex &index)
{
    DECL_TRACER("TDropTargetDialog::on_listViewDropTargets_clicked(const QModelIndex &index)");

    QItemSelectionModel *model = ui->listViewDropTargets->selectionModel();

    if (!model)
        return;

    ui->pushButtonDelete->setEnabled(model->hasSelection());
    ui->pushButtonRename->setEnabled(model->hasSelection());
}

void TDropTargetDialog::on_pushButtonNew_clicked()
{
    DECL_TRACER("TDropTargetDialog::on_pushButtonNew_clicked()");

    bool accepted = false;

    const QString name = QInputDialog::getText(
        this,
        tr("New group"),
        tr("Group name:"),
        QLineEdit::Normal,
        QString(""),
        &accepted
    );

    if (!accepted || name.isEmpty() || doExist(name))
        return;

    QStandardItem *item = new QStandardItem(name);
    mModel->appendRow(item);
    ConfigMain::DROPGROUPS_t dgroup;
    dgroup.name = name;
    dgroup.id = nextID();
}

void TDropTargetDialog::on_pushButtonDelete_clicked()
{
    DECL_TRACER("TDropTargetDialog::on_pushButtonDelete_clicked()");

    QItemSelectionModel *model = ui->listViewDropTargets->selectionModel();

    if (!model || !model->hasSelection())
        return;

    QModelIndexList idxList = model->selectedRows();

    for (int i = 0; i < idxList.size(); ++i)
    {
        QString name = idxList[i].data().toString();
        mModel->removeRow(idxList[i].row());

        QList<ConfigMain::DROPGROUPS_t>::iterator iter;

        for (iter = mGroups.begin(); iter != mGroups.end(); ++iter)
        {
            if (iter->name == name)
            {
                mGroups.erase(iter);
                break;
            }
        }
    }
}

void TDropTargetDialog::on_pushButtonRename_clicked()
{
    DECL_TRACER("TDropTargetDialog::on_pushButtonRename_clicked()");

    bool accepted = false;
    QString group = getSelectedGroupName();

    if (group.isEmpty())
        return;

    const QString name = QInputDialog::getText(
        this,
        tr("Rename group"),
        tr("Group name:"),
        QLineEdit::Normal,
        group,
        &accepted
    );

    if (!accepted || name.isEmpty() || doExist(name))
        return;

}


void TDropTargetDialog::on_pushButtonUndo_clicked()
{

}


void TDropTargetDialog::on_pushButtonRedo_clicked()
{

}

void TDropTargetDialog::on_tableViewMemberButtons_clicked(const QModelIndex &index)
{

}


void TDropTargetDialog::on_tableViewAvailableTargetButtons_clicked(const QModelIndex &index)
{

}

void TDropTargetDialog::on_tableViewDraggableButtons_clicked(const QModelIndex &index)
{

}

void TDropTargetDialog::on_pushButtonOk_clicked()
{

}

bool TDropTargetDialog::doExist(const QString &name)
{
    DECL_TRACER("TDropTargetDialog::doExist(const QString &name)");

    QList<ConfigMain::DROPGROUPS_t> dgroups = TConfMain::Current().getDropGroups();

    for (int i = 0; i < dgroups.size(); ++i)
    {
        if (dgroups[i].name == name)
            return true;
    }

    return false;
}

int TDropTargetDialog::nextID()
{
    DECL_TRACER("TDropTargetDialog::nextID()");

    int id = -1;
    QList<ConfigMain::DROPGROUPS_t>::iterator iter;

    for (iter = mGroups.begin(); iter != mGroups.end(); ++iter)
    {
        if (iter->id > id)
            id = iter->id;
    }

    return id + 1;
}

QString TDropTargetDialog::getSelectedGroupName()
{
    DECL_TRACER("TDropTargetDialog::getSelectedGroupName()");

    QItemSelectionModel *model = ui->listViewDropTargets->selectionModel();

    if (!model || !model->hasSelection())
        return QString();

    QModelIndexList idxList = model->selectedRows();

    if (idxList.size() <= 0)
        return QString();

    return idxList[0].data().toString();
}

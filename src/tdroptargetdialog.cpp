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
#include <qnamespace.h>
#include <qobject.h>
#include <qstandarditemmodel.h>
#include <qtpreprocessorsupport.h>

#include "tdroptargetdialog.h"
#include "tundoredo.h"
#include "tconfmain.h"
#include "tmaps.h"
#include "tobjecthandler.h"
#include "ui_tdroptargetdialog.h"
#include "terror.h"

using std::vector;
using std::string;

const QString thisTag("DropTarget");

TDropTargetDialog::TDropTargetDialog(QWidget *parent)
    : QDialog(parent),
      ui(new Ui::TDropTargetDialog)
{
    DECL_TRACER("TDropTargetDialog::TDropTargetDialog(QWidget *parent)");

    ui->setupUi(this);

    mUr = new TUndoRedo(this);
    connect(mUr, &TUndoRedo::undoObjects, this, &TDropTargetDialog::onUndoObjects);
    connect(mUr, &TUndoRedo::redoObjects, this, &TDropTargetDialog::onRedoObjects);

    init();
}

TDropTargetDialog::~TDropTargetDialog()
{
    DECL_TRACER("TDropTargetDialog::~TDropTargetDialog()");

    delete ui;

    disconnect(mUr, &TUndoRedo::undoObjects, this, &TDropTargetDialog::onUndoObjects);
    disconnect(mUr, &TUndoRedo::redoObjects, this, &TDropTargetDialog::onRedoObjects);

    delete mUr;
}

void TDropTargetDialog::init()
{
    DECL_TRACER("TDropTargetDialog::init()");

    ui->pushButtonDelete->setEnabled(false);
    ui->pushButtonRename->setEnabled(false);
    ui->toolButtonMoveUp->setEnabled(false);
    ui->toolButtonMoveDown->setEnabled(false);
    ui->pushButtonUndo->setEnabled(false);
    ui->pushButtonRedo->setEnabled(false);

    if (!mInitialized)
    {
        mModel = new QStandardItemModel(this);
        mMbModel = new QStandardItemModel(this);
        mAtModel = new QStandardItemModel(this);
        mDbModel = new QStandardItemModel(this);
    }
    else    // Erase contents of views
    {
        mModel->clear();
        mMbModel->clear();
        mAtModel->clear();
        mDbModel->clear();
    }

    QStringList headers = { "Page", "Button", "Port", "Address" };
    mMbModel->setHorizontalHeaderLabels(headers);
    mAtModel->setHorizontalHeaderLabels(headers);
    mDbModel->setHorizontalHeaderLabels(headers);
    mGroups = TConfMain::Current().getDropGroups();

    for (int i = 0; i < mGroups.size(); ++i)
    {
        QStandardItem *item = new QStandardItem(mGroups[i].name);
        mModel->appendRow(item);

        if (i == 0 && mGroups[i].dgItems.size() > 0)
        {
            fillMemberButtons(mGroups[i].dgItems);
            fillAvailableTargets(mGroups[i].name);
            mActGroup = mGroups[i].name;
            MSG_DEBUG("Actual selected group: " << mActGroup.toStdString());
        }
    }

    if (!mGroups.empty())
        fillDraggableButtons(mGroups[0].name);

    if (!mInitialized)
    {
        ui->listViewDropTargets->setModel(mModel);
        ui->tableViewMemberButtons->setModel(mMbModel);
        ui->tableViewAvailableTargetButtons->setModel(mAtModel);
        ui->tableViewDraggableButtons->setModel(mDbModel);
    }

    ui->tableViewMemberButtons->horizontalHeader()->setStretchLastSection(true);
    ui->tableViewAvailableTargetButtons->horizontalHeader()->setStretchLastSection(true);
    ui->tableViewDraggableButtons->horizontalHeader()->setStretchLastSection(true);
    const QSignalBlocker viewDropTargets(ui->listViewDropTargets);
    QItemSelectionModel *model = ui->listViewDropTargets->selectionModel();

    if (model)
    {
        model->setCurrentIndex(mModel->index(0, 0), QItemSelectionModel::Select);
        connect(model, &QItemSelectionModel::selectionChanged, this, &TDropTargetDialog::onSelectionChanged);
        ui->pushButtonDelete->setEnabled(true);
        ui->pushButtonRename->setEnabled(true);
    }

    mInitialized = true;
}

void TDropTargetDialog::fillMemberButtons(QList<ConfigMain::DGITEMS_t> &list)
{
    DECL_TRACER("TDropTargetDialog::fillMemberButtons(QList<ConfigMain::DGITEMS_t> &list)");

    for (int j = 0; j < list.size(); ++j)
    {
        QStandardItem *item3 = new QStandardItem(QString("%1").arg(list[j].port));
        item3->setTextAlignment(Qt::AlignRight);

        if (list[j].port == 0)
            item3->setBackground(QBrush(Qt::red));

        QStandardItem *item4 = new QStandardItem(QString("%1").arg(list[j].code));
        item4->setTextAlignment(Qt::AlignRight);

        if (list[j].code == 0)
            item4->setBackground(QBrush(Qt::red));

        mMbModel->appendRow(QList<QStandardItem *>{
            new QStandardItem(list[j].pgName),
            new QStandardItem(list[j].btnName),
            item3, item4
        });
    }
}

void TDropTargetDialog::fillAvailableTargets(const QString &group)
{
    DECL_TRACER("TDropTargetDialog::fillAvailableTargets(const QString &group)");

    QList<Maps::MAP_DRTM_T> drtm = TMaps::Current().getDropTargetButtons(mGroups, group);

    for (int i = 0; i < drtm.size(); ++i)
    {
        // Get the object to find out the address code and port
        ObjHandler::TOBJECT_t obj = TPageHandler::Current().getObject(drtm[i].pg, drtm[i].bt);
        // Create the items for the table
        QStandardItem *item3 = new QStandardItem(QString("%1").arg(obj.ap));
        item3->setTextAlignment(Qt::AlignRight);

        if (obj.ap == 0)
            item3->setBackground(QBrush(Qt::red));

        QStandardItem *item4 = new QStandardItem(QString("%1").arg(obj.ad));
        item4->setTextAlignment(Qt::AlignRight);

        if (obj.ad == 0)
            item4->setBackground(QBrush(Qt::red));
        // Append a new row to the table
        mAtModel->appendRow(QList<QStandardItem *>{
            new QStandardItem(drtm[i].pn),
            new QStandardItem(drtm[i].bn),
            item3, item4
        });
    }
}

void TDropTargetDialog::fillDraggableButtons(const QString &group)
{
    DECL_TRACER("TDropTargetDialog::fillDraggableButtons(const QString &group)");

    QList<Maps::MAP_DRGM_T> drgm = TMaps::Current().getDragableButtons(group);

    for (int i = 0; i < drgm.size(); ++i)
    {
        // Get the object to find out the address code and port
        ObjHandler::TOBJECT_t obj = TPageHandler::Current().getObject(drgm[i].pg, drgm[i].bt);
        // Create the items for the table
        QStandardItem *item3 = new QStandardItem(QString("%1").arg(obj.ap));
        item3->setTextAlignment(Qt::AlignRight);

        if (obj.ap == 0)
            item3->setBackground(QBrush(Qt::red));

        QStandardItem *item4 = new QStandardItem(QString("%1").arg(obj.ad));
        item4->setTextAlignment(Qt::AlignRight);

        if (obj.ad == 0)
            item4->setBackground(QBrush(Qt::red));
        // Append a new row to the table
        mDbModel->appendRow(QList<QStandardItem *>{
            new QStandardItem(drgm[i].pn),
            new QStandardItem(drgm[i].bn),
            item3, item4
        });
    }
}

void TDropTargetDialog::update(const QString &group)
{
    DECL_TRACER("TDropTargetDialog::update(const QString &group)");

    // Clear tables
    mMbModel->clear();
    mAtModel->clear();
    mDbModel->clear();
    // Fill the tables again
    QList<ConfigMain::DROPGROUPS_t>::iterator iter;

    for (iter = mGroups.begin(); iter != mGroups.end(); ++iter)
    {
        if (iter->name == group)
        {
            fillMemberButtons(iter->dgItems);
            fillAvailableTargets(group);
            fillDraggableButtons(group);
            break;
        }
    }
}

int TDropTargetDialog::getGroupIndex()
{
    DECL_TRACER("TDropTargetDialog::getGroupIndex()");

    int idx = -1;

    for (int i = 0; i < mGroups.size(); ++i)
    {
        QList<ConfigMain::DROPGROUPS_t>::iterator iter;

        for (iter = mGroups.begin(); iter != mGroups.end(); ++iter)
        {
            if (iter->id == i)
            {
                idx = i;
                break;
            }
        }

        if (idx >= 0)
            break;
    }

    if (idx < 0)
        idx = mGroups.size();

    return idx;
}

void TDropTargetDialog::onSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected)
{
    DECL_TRACER("TDropTargetDialog::onSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected)");

    Q_UNUSED(deselected);
    ui->pushButtonDelete->setEnabled(!selected.empty());
    ui->pushButtonRename->setEnabled(!selected.empty());
}

void TDropTargetDialog::onUndoObjects(int number)
{
    DECL_TRACER("TDropTargetDialog::onUndoObjects(int number)");

    if (number > 0)
        ui->pushButtonUndo->setEnabled(true);
    else
        ui->pushButtonUndo->setEnabled(false);
}

void TDropTargetDialog::onRedoObjects(int number)
{
    DECL_TRACER("TDropTargetDialog::onRedoObjects(int number)");

    if (number > 0)
        ui->pushButtonRedo->setEnabled(true);
    else
        ui->pushButtonRedo->setEnabled(false);
}

void TDropTargetDialog::on_listViewDropTargets_clicked(const QModelIndex &index)
{
    DECL_TRACER("TDropTargetDialog::on_listViewDropTargets_clicked(const QModelIndex &index)");

    QItemSelectionModel *model = ui->listViewDropTargets->selectionModel();

    if (!model)
        return;

    ui->pushButtonDelete->setEnabled(model->hasSelection());
    ui->pushButtonRename->setEnabled(model->hasSelection());

    if (!mModel)
    {
        MSG_WARNING("No model defined for group name list box!");
        return;
    }

    mActGroup = mModel->data(index).toString();
    MSG_DEBUG("Actual selected group: " << mActGroup.toStdString());
    update(mActGroup);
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

    addGroup(name);
}

void TDropTargetDialog::addGroup(const QString &name)
{
    DECL_TRACER("TDropTargetDialog::addGroup(const QString &name)");

    QStandardItem *item = new QStandardItem(name);
    mModel->appendRow(item);
    ConfigMain::DROPGROUPS_t dgroup;
    dgroup.name = name;
    dgroup.id = nextID();
    mGroups.append(dgroup);
    TConfMain::Current().setDropGroups(mGroups);
    mUr->pushUndo(thisTag, UR_DROPGROUPNAME_ADD, dgroup.name.toStdString().c_str(), dgroup.name.length());
}

void TDropTargetDialog::on_pushButtonDelete_clicked()
{
    DECL_TRACER("TDropTargetDialog::on_pushButtonDelete_clicked()");

    QItemSelectionModel *model = ui->listViewDropTargets->selectionModel();

    if (!model || !model->hasSelection())
        return;

    QModelIndexList idxList = model->selectedRows();

    QString name = idxList[0].data().toString();
    mModel->removeRow(idxList[0].row());

    QList<ConfigMain::DROPGROUPS_t>::iterator iter;

    for (iter = mGroups.begin(); iter != mGroups.end(); ++iter)
    {
        if (iter->name == name)
        {
            mGroups.erase(iter);
            break;
        }
    }

    model->clearSelection();

    if (mModel->rowCount() > 0)
    {
        model->setCurrentIndex(mModel->index(0, 0), QItemSelectionModel::Select);
        mActGroup = mGroups[0].name;
        update(mActGroup);
    }
    else
        update("");

    // Delete the drag/drop group realy
    QList<Maps::MAP_DRGM_T> drgm = TMaps::Current().getDragableButtons(name);
    QList<Maps::MAP_DRGM_T>::iterator drIter;

    for (drIter = drgm.begin(); drIter != drgm.end(); ++drIter)
    {
        Page::PAGE_t *page = TPageHandler::Current().getPage(drIter->pg);

        if (!page)
        {
            MSG_WARNING("Page " << drIter->pg << " not found!");
            continue;
        }

        for (int i = 0; i < page->objects.size(); ++i)
        {
            if (page->objects[i]->getButtonIndex() == drIter->bt)
            {
                QString drtm = page->objects[i]->getDragDropTarget();
                QString drgm = page->objects[i]->getDragDropGroup();
                mUr->pushUndo(thisTag, UR_DRTM, drtm.data(), drtm.length());
                mUr->pushUndo(thisTag, UR_DRGM, drgm.data(), drgm.length());
                page->objects[i]->setDragDropTarget("");
                page->objects[i]->setDragDropGroup("");
            }
        }
    }

    TMaps::Current().deleteGroupDrgm(name);
    TConfMain::Current().setDropGroups(mGroups);
    mUr->pushUndo(thisTag, UR_DROPGROUPNAME_DELETE, name.data(), name.length());
}

void TDropTargetDialog::on_pushButtonRename_clicked()
{
    DECL_TRACER("TDropTargetDialog::on_pushButtonRename_clicked()");

    bool accepted = false;

    if (mActGroup.isEmpty())
        return;

    const QString name = QInputDialog::getText(
        this,
        tr("Rename group"),
        tr("Group name:"),
        QLineEdit::Normal,
        mActGroup,
        &accepted
    );

    if (!accepted || name.isEmpty() || doExist(name))
        return;

    renameGroup(mActGroup, name);
}

void TDropTargetDialog::renameGroup(const QString& old, const QString &name)
{
    DECL_TRACER("TDropTargetDialog::renameGroup(const QString& old, const QString &name)");

    QItemSelectionModel *model = ui->listViewDropTargets->selectionModel();

    if (!model || !model->hasSelection())
        return;

    int idx = 0;
    QList<ConfigMain::DROPGROUPS_t>::iterator iter;

    for (iter = mGroups.begin(); iter != mGroups.end(); ++iter)
    {
        if (iter->name == old)
        {
            iter->name = name;
            mModel->item(idx)->setText(name);
            QStringList names = { old, name };
            mUr->pushUndo(thisTag, UR_DROPGROUPNAME_RENAME, &names, sizeof(names));
            break;
        }

        idx++;
    }

    TMaps::Current().renameGroupDrgm(old, name);
    // Rename the drag/drop group realy
    QList<Maps::MAP_DRGM_T> drgm = TMaps::Current().getDragableButtons(name);
    QList<Maps::MAP_DRGM_T>::iterator drIter;

    for (drIter = drgm.begin(); drIter != drgm.end(); ++drIter)
    {
        Page::PAGE_t *page = TPageHandler::Current().getPage(drIter->pg);

        if (!page)
        {
            MSG_WARNING("Page " << drIter->pg << " not found!");
            continue;
        }

        for (int i = 0; i < page->objects.size(); ++i)
        {
            if (page->objects[i]->getButtonIndex() == drIter->bt)
                page->objects[i]->setDragDropGroup(name);
        }
    }

    TConfMain::Current().setDropGroups(mGroups);
    mActGroup = name;
}


void TDropTargetDialog::on_pushButtonUndo_clicked()
{
    DECL_TRACER("TDropTargetDialog::on_pushButtonUndo_clicked()");

    UR_t ur{UR_INVALID};
    void *data{nullptr};
    size_t size{0};

    int handle = mUr->getFirstUndo(thisTag, &ur);
    MSG_DEBUG("Got handle " << handle << " and ur: " << ur);

    if (handle < 0)
        return;

    if (ur == UR_DROPGROUPNAME_ADD)
    {
        data = mUr->popUndo(thisTag, ur, &size);

        if (!data)
        {
            MSG_WARNING("Got no undo add data!");
            return;
        }

        string sname(static_cast<char *>(data), size);
        MSG_DEBUG("Group name: " << sname << ". Size: " << size);
        QString name(QString("%1").arg(sname));
        QList<QStandardItem *> items = mModel->findItems(name);
        MSG_DEBUG("Found " << items.size() << " items ...");

        if (!items.empty())
        {
            mModel->removeRow(items[0]->row());

            QList<ConfigMain::DROPGROUPS_t>::iterator iter;

            for (iter = mGroups.begin(); iter != mGroups.end(); ++iter)
            {
                if (iter->name == name)
                {
                    mGroups.erase(iter);
                    break;
                }
            }

            TConfMain::Current().deleteDragDropGroup(name);
        }
    }
    else if (ur == UR_DROPGROUPNAME_RENAME)
    {
        data = mUr->popUndo(thisTag, ur, &size);

        if (!data)
        {
            MSG_WARNING("Got no undo rename data!");
            return;
        }

        QStringList *list = static_cast<QStringList *>(data);

        if (!list || list->size() != 2)
        {
            MSG_WARNING("Got invalid QStringList!");
            return;
        }

        int idx = 0;
        QList<ConfigMain::DROPGROUPS_t>::iterator iter;

        for (iter = mGroups.begin(); iter != mGroups.end(); ++iter)
        {
            if (iter->name == list->at(1))
            {
                iter->name = list->at(0);
                mModel->item(idx)->setText(iter->name);
                break;
            }

            idx++;
        }

        TMaps::Current().renameGroupDrgm(list->at(1), list->at(0));
        QList<Maps::MAP_DRGM_T> drgm = TMaps::Current().getDragableButtons(list->at(0));
        QList<Maps::MAP_DRGM_T>::iterator drIter;

        for (drIter = drgm.begin(); drIter != drgm.end(); ++drIter)
        {
            Page::PAGE_t *page = TPageHandler::Current().getPage(drIter->pg);

            if (!page)
            {
                MSG_WARNING("Page " << drIter->pg << " not found!");
                continue;
            }

            for (int i = 0; i < page->objects.size(); ++i)
            {
                if (page->objects[i]->getButtonIndex() == drIter->bt)
                    page->objects[i]->setDragDropGroup(list->at(0));
            }
        }

        TConfMain::Current().setDropGroups(mGroups);
        mActGroup = list->at(0);
    }
}


void TDropTargetDialog::on_pushButtonRedo_clicked()
{
    DECL_TRACER("TDropTargetDialog::on_pushButtonRedo_clicked()");

    UR_t ur{UR_INVALID};
    void *data{nullptr};
    size_t size{0};

    int handle = mUr->getFirstRedo(thisTag, &ur);
    MSG_DEBUG("Got handle " << handle << " and ur: " << ur);

    if (handle < 0)
        return;

    if (ur == UR_DROPGROUPNAME_ADD)
    {
        data = mUr->popRedo(thisTag, ur, &size);

        if (!data)
        {
            MSG_WARNING("Got no redo add data!");
            return;
        }

        string sname(static_cast<char *>(data), size);
        MSG_DEBUG("Group name: " << sname << ". Size: " << size);
        QString name(QString("%1").arg(sname));
        addGroup(name);
    }
    else if (ur == UR_DROPGROUPNAME_RENAME)
    {
        data = mUr->popRedo(thisTag, ur, &size);

        if (!data)
        {
            MSG_WARNING("Got no redo rename data!");
            return;
        }

        QStringList *list = static_cast<QStringList *>(data);

        if (list->size() != 2)
        {
            MSG_WARNING("Got invalid list of group names!");
            delete list;
            return;
        }

        renameGroup(list->at(1), list->at(0));
    }
}

void TDropTargetDialog::on_tableViewMemberButtons_clicked(const QModelIndex &index)
{
    DECL_TRACER("TDropTargetDialog::on_tableViewMemberButtons_clicked(const QModelIndex &index)");

    QItemSelectionModel *selModel = ui->tableViewMemberButtons->selectionModel();

    if (!selModel)
        return;

    if (!selModel->hasSelection())
        mAtTableSelected = -1;

    if (!selModel->isSelected(index))
        return;

    mMbTableSelected = index.row();
    ui->toolButtonMoveDown->setEnabled(true);
}


void TDropTargetDialog::on_tableViewAvailableTargetButtons_clicked(const QModelIndex &index)
{
    DECL_TRACER("TDropTargetDialog::on_tableViewAvailableTargetButtons_clicked(const QModelIndex &index)");

    QItemSelectionModel *selModel = ui->tableViewAvailableTargetButtons->selectionModel();

    if (!selModel)
        return;

    if (!selModel->hasSelection())
        mAtTableSelected = -1;

    if (!selModel->isSelected(index))
        return;

    mAtTableSelected = index.row();
    ui->toolButtonMoveUp->setEnabled(true);
    MSG_DEBUG("Selected row: " << mAtTableSelected);
}

void TDropTargetDialog::on_tableViewDraggableButtons_clicked(const QModelIndex &index)
{

}

void TDropTargetDialog::on_toolButtonMoveUp_clicked()
{
    DECL_TRACER("TDropTargetDialog::on_toolButtonMoveUp_clicked");

    if (mAtTableSelected < 0)
        return;

    QString pn = mAtModel->index(mAtTableSelected, 0).data().toString();
    QString bn = mAtModel->index(mAtTableSelected, 1).data().toString();
    vector<Maps::MAP_DRTM_T> drtm = TMaps::Current().getAllDropTargetButtons();
    int index = -1;
    vector<Maps::MAP_DRTM_T>::iterator drIter;
    int i = 0;

    for (drIter = drtm.begin(); drIter != drtm.end(); ++drIter)
    {
        if (drIter->pn == pn && drIter->bn == bn)
        {
            index = i;
            break;
        }

        i++;
    }

    if (index < 0)
    {
        MSG_DEBUG("Actual selected group: " << mActGroup.toStdString() << ". Index: " << mAtTableSelected);
        MSG_WARNING("Selected drop target not found! (pn: " << pn.toStdString() << ", bn: " << bn.toStdString() << ")");
        return;
    }

    QList<ConfigMain::DROPGROUPS_t>::Iterator iter;

    for (iter = mGroups.begin(); iter != mGroups.end(); ++iter)
    {
        if (iter->name == mActGroup)
        {
            ConfigMain::DGITEMS_t dgitem;
            dgitem.btnID = drtm[index].bt;
            dgitem.btnName = bn;
            dgitem.pgID = drtm[index].pg;
            dgitem.pgName = pn;
            // Get the object to find out the address code and port
            ObjHandler::TOBJECT_t obj = TPageHandler::Current().getObject(drtm[i].pg, drtm[i].bt);
            dgitem.port = obj.ap;
            dgitem.code = obj.ad;
            dgitem.index = iter->dgItems.count();
            iter->dgItems.append(dgitem);
            update(mActGroup);
            TConfMain::Current().setDropGroups(mGroups);
            break;
        }
    }
}

void TDropTargetDialog::on_toolButtonMoveDown_clicked()
{
    DECL_TRACER("TDropTargetDialog::on_toolButtonMoveDown_clicked()");

    QString pn = mMbModel->index(mMbTableSelected, 0).data().toString();
    QString bn = mMbModel->index(mMbTableSelected, 1).data().toString();
    vector<Maps::MAP_DRTM_T> drtm = TMaps::Current().getAllDropTargetButtons();
    vector<Maps::MAP_DRTM_T>::iterator drIter;
    bool dropped = false;

    for (drIter = drtm.begin(); drIter != drtm.end(); ++drIter)
    {
        if (drIter->pn == pn && drIter->bn == bn)
        {
            QList<ConfigMain::DROPGROUPS_t>::Iterator iter;

            for (iter = mGroups.begin(); iter != mGroups.end(); ++iter)
            {
                QList<ConfigMain::DGITEMS_t>::Iterator dgIter;

                for (dgIter = iter->dgItems.begin(); dgIter != iter->dgItems.end(); ++dgIter)
                {
                    if (dgIter->pgName == pn && dgIter->btnName == bn)
                    {
                        iter->dgItems.erase(dgIter);
                        dropped = true;
                        break;
                    }
                }

                if (dropped)
                    break;
            }
        }

        if (dropped)
            break;
    }

    if (dropped)
    {
        update(mActGroup);
        TConfMain::Current().setDropGroups(mGroups);
    }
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

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDoc.hpp"

#include <QAction>
#include <QClipboard>
#include <QGuiApplication>
#include <QList>
#include <QMenu>
#include <QPoint>
#include <QTreeWidget>

bool treeRowShown(const QTreeWidgetItem *item);

namespace {

void addFileIndex(QList<int> *files, const QTreeWidgetItem *item, const DiffDoc &doc)
{
    if (!treeRowShown(item))
        return;
    const int file = item->data(0, Qt::UserRole).toInt();
    if (file >= 0 && file < doc.files.size() && !files->contains(file))
        files->append(file);
    for (int index = 0; index < item->childCount(); ++index)
        addFileIndex(files, item->child(index), doc);
}

void collectMenuFiles(QList<int> *files, const QTreeWidgetItem *item, const DiffDoc &doc)
{
    if (!treeRowShown(item))
        return;
    if (item->isSelected())
        addFileIndex(files, item, doc);
    for (int index = 0; index < item->childCount(); ++index)
        collectMenuFiles(files, item->child(index), doc);
}

QString menuDiff(const QTreeWidget *tree, const DiffDoc &doc, const QPoint &pos)
{
    QList<int> files;
    QTreeWidgetItem *hit = tree->itemAt(pos);
    if (!hit)
        return {};
    if (!hit->isSelected() || tree->selectedItems().size() < 2)
        addFileIndex(&files, hit, doc);
    else {
        for (int index = 0; index < tree->topLevelItemCount(); ++index)
            collectMenuFiles(&files, tree->topLevelItem(index), doc);
    }
    return filesDiff(doc, files);
}

} // namespace

void addCopyDiff(QMenu *menu, const QTreeWidget *tree, const DiffDoc &doc, const QPoint &pos)
{
    QAction *action = menu->addAction(QStringLiteral("Copy Diff"));
    action->setObjectName(QStringLiteral("copyDiff"));
    action->setEnabled(!menuDiff(tree, doc, pos).isEmpty());
}

bool copyPickedDiff(const QAction *picked, const QTreeWidget *tree, const DiffDoc &doc, const QPoint &pos)
{
    if (picked->objectName() != QLatin1String("copyDiff"))
        return false;
    QGuiApplication::clipboard()->setText(menuDiff(tree, doc, pos));
    return true;
}

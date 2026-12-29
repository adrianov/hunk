// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "DiffColors.hpp"
#include "MainSeen.hpp"
#include "MdView.hpp"

#include <QCursor>
#include <QHash>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QStringList>
#include <QTreeWidget>

bool bodyMatches(const FileDiff &file, const QString &query, QHash<QString, QString> *cache);

bool matchesQuery(const FileDiff &file, const QString &query)
{
    if (query.isEmpty())
        return true;
    return file.title().contains(query, Qt::CaseInsensitive) || file.shortName().contains(query, Qt::CaseInsensitive);
}

namespace {

struct Group {
    QString folder;
    QList<int> files;
};

void addFile(QList<Group> *groups, QHash<QString, int> *index, int fileIndex, const QString &folder)
{
    if (!index->contains(folder)) {
        index->insert(folder, groups->size());
        groups->push_back(Group{folder, {}});
    }
    (*groups)[index->value(folder)].files.push_back(fileIndex);
}

QList<Group> collectGroups(const DiffDoc &doc, const QString &query, const QString &search,
                           const QHash<QString, QString> &hidden, QHash<QString, QString> *cache)
{
    QList<Group> groups;
    QHash<QString, int> index;
    for (int fileIndex : listedOrder(doc)) {
        const FileDiff &file = doc.files.at(fileIndex);
        if (fileHidden(file, hidden) || !matchesQuery(file, query) || !bodyMatches(file, search, cache))
            continue;
        addFile(&groups, &index, fileIndex, file.folder());
    }
    return groups;
}

void tagCounts(QTreeWidgetItem *item, const FileDiff &file)
{
    if (!file.adds && !file.dels)
        return;
    item->setData(0, Qt::UserRole + 1, file.adds);
    item->setData(0, Qt::UserRole + 2, file.dels);
}

QString fileTip(const FileDiff &file, bool stale)
{
    QString tip = file.title();
    if (const QString when = file.lifeTip(); !when.isEmpty())
        tip += QLatin1Char('\n') + when;
    if (stale)
        tip += QStringLiteral("\nChanged since you reviewed it");
    return tip;
}

void addFileItem(QTreeWidgetItem *folderItem, const FileDiff &file, int fileIndex, const QHash<QString, QString> &seen,
                 const QWidget *tree)
{
    auto *item = new QTreeWidgetItem(folderItem, {file.shortName()});
    item->setData(0, Qt::UserRole, fileIndex);
    item->setData(0, kTreePathRole, file.path());
    tagCounts(item, file);
    if (file.added)
        item->setForeground(0, kAddFg);
    else if (file.removed)
        item->setForeground(0, kDelFg);
    const bool stale = staleFile(file, seen);
    if (stale)
        item->setBackground(0, staleBg(tree));
    item->setToolTip(0, fileTip(file, stale));
}

void addFolder(QTreeWidget *tree, const Group &group, const DiffDoc &doc, const QHash<QString, QString> &seen)
{
    const QString name = group.folder.isEmpty() ? QStringLiteral("(root)") : group.folder;
    auto *folderItem = new QTreeWidgetItem(tree, {name});
    folderItem->setData(0, Qt::UserRole, -1);
    folderItem->setForeground(0, kMuted);
    folderItem->setToolTip(0, group.folder);
    for (int fileIndex : group.files)
        addFileItem(folderItem, doc.files.at(fileIndex), fileIndex, seen, tree);
}

int selectedFiles(const QTreeWidget *tree)
{
    int count = 0;
    for (const QTreeWidgetItem *item : tree->selectedItems()) {
        if (item->data(0, Qt::UserRole).toInt() >= 0)
            ++count;
    }
    return count;
}

} // namespace

void MainWindow::loadSeen()
{
    m_seen = readSeen(m_root);
    m_hidden = readHidden(m_root);
}

void MainWindow::markSeenFile(int file)
{
    if (m_smoke || m_root.isEmpty() || file < 0 || file >= m_doc.files.size())
        return;
    const FileDiff &diff = m_doc.files.at(file);
    const QString stamp = changeStamp(diff);
    if (m_seen.value(diff.path()) == stamp)
        return;
    m_seen.insert(diff.path(), stamp);
    writeSeen(m_root, m_seen);
    clearSeenMark(m_tree, file);
}

void MainWindow::fillTree(bool project)
{
    m_diff->setSearch(m_search->text().trimmed());
    const TreePin pin = treePin(project);
    const QStringList keep = selectedTreePaths(project);
    m_treePinFile = -1;
    m_navLock = true;
    m_tree->setProperty("checkHot", 0);
    m_tree->clear();
    if (project)
        addHits();
    else
        fillGroups();
    m_tree->expandAll();
    restoreTree(keep, pin, project);
    m_navLock = false;
}

void MainWindow::fillGroups()
{
    for (const Group &group :
         collectGroups(m_doc, m_filter->text().trimmed(), m_search->text().trimmed(), m_hidden, &m_bodies))
        addFolder(m_tree, group, m_doc, m_seen);
}

void MainWindow::rebuildTree()
{
    fillTree(projectSearch());
}

void MainWindow::selectTreeFile(int file)
{
    if (m_navLock)
        return;
    markSeenFile(file);
    m_navLock = true;
    const auto keep = selectedFiles(m_tree) > 1 ? QItemSelectionModel::Current : QItemSelectionModel::ClearAndSelect;
    const bool pinned = file == m_treePinFile;
    m_treePinFile = -1;
    for (QTreeWidgetItem *item : m_tree->findItems(QStringLiteral("*"), Qt::MatchWildcard | Qt::MatchRecursive)) {
        if (item->data(0, Qt::UserRole).toInt() == file) {
            m_tree->setCurrentItem(item, 0, keep);
            if (!pinned)
                m_tree->scrollToItem(item);
            break;
        }
    }
    m_md->track(file, m_doc, m_root);
    m_navLock = false;
}

// Follow the diff only while one file is selected and the pointer is not on the list.
void MainWindow::followTreeFile(int file)
{
    if (m_navLock || !m_tree)
        return;
    const int selected = selectedFiles(m_tree);
    if (selected > 1)
        return;
    if (selected > 0 && m_tree->rect().contains(m_tree->mapFromGlobal(QCursor::pos())))
        return;
    selectTreeFile(file);
}

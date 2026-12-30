// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"

#include <QMenu>
#include <QSet>
#include <QTreeWidget>

#include <algorithm>

bool treeRowShown(const QTreeWidgetItem *item);

namespace {

QList<int> treeFiles(QTreeWidget *tree)
{
    QList<int> files;
    for (QTreeWidgetItem *item : tree->findItems(QStringLiteral("*"), Qt::MatchWildcard | Qt::MatchRecursive)) {
        const int index = item->data(0, Qt::UserRole).toInt();
        if (index >= 0 && treeRowShown(item))
            files.append(index);
    }
    return files;
}

int neighborFile(const QList<int> &files, int file)
{
    const int at = files.indexOf(file);
    if (at < 0)
        return -1;
    if (at + 1 < files.size())
        return files.at(at + 1);
    return at > 0 ? files.at(at - 1) : -1;
}

QStringList listedPaths(QTreeWidget *tree, const DiffDoc &doc)
{
    QStringList paths;
    for (int file : treeFiles(tree))
        paths.append(doc.files.at(file).path());
    return paths;
}

int lastGone(const QStringList &paths, const QSet<QString> &gone)
{
    int last = -1;
    for (int index = 0; index < paths.size(); ++index) {
        if (gone.contains(paths.at(index)))
            last = index;
    }
    return last;
}

QString keptFrom(const QStringList &paths, const QSet<QString> &gone, int start, int step)
{
    for (int index = start; index >= 0 && index < paths.size(); index += step) {
        if (!gone.contains(paths.at(index)))
            return paths.at(index);
    }
    return {};
}

} // namespace

int MainWindow::firstShownFile(const QTreeWidgetItem *item) const
{
    if (!item || !treeRowShown(item))
        return -1;
    const int index = item->data(0, Qt::UserRole).toInt();
    if (index >= 0)
        return index;
    for (int child = 0; child < item->childCount(); ++child) {
        const int found = firstShownFile(item->child(child));
        if (found >= 0)
            return found;
    }
    return -1;
}

int MainWindow::nextListed(int file) const
{
    return neighborFile(treeFiles(m_tree), file);
}

QString MainWindow::stayListed(const QSet<QString> &gone) const
{
    const QStringList paths = listedPaths(m_tree, m_doc);
    const int last = lastGone(paths, gone);
    const QString next = keptFrom(paths, gone, last + 1, 1);
    return next.isEmpty() ? keptFrom(paths, gone, last - 1, -1) : next;
}

bool MainWindow::markReviewedPaths(const QStringList &paths, QSet<QString> *gone, QList<int> *opened)
{
    bool hidden = false;
    for (const QString &path : paths) {
        const int file = fileNamed(m_doc, path);
        if (file < 0)
            continue;
        gone->insert(path);
        if (m_doc.files.at(file).opened)
            opened->append(file);
        else {
            noteReviewed(m_doc.files.at(file));
            hidden = true;
        }
    }
    return hidden;
}

void MainWindow::closeOpenedFiles(QList<int> files)
{
    std::sort(files.begin(), files.end(), std::greater<int>());
    for (int file : files)
        closeOpened(file);
}

void MainWindow::hideReviewedFiles(const QStringList &paths)
{
    if (m_smoke || m_root.isEmpty() || paths.isEmpty())
        return;
    QSet<QString> gone;
    QList<int> opened;
    const bool hidden = markReviewedPaths(paths, &gone, &opened);
    const QString stay = stayListed(gone);
    if (hidden)
        applyHidden();
    closeOpenedFiles(opened);
    if (!stay.isEmpty())
        showListed(fileNamed(m_doc, stay));
}

void MainWindow::showListed(int file)
{
    if (file < 0)
        return;
    selectTreeFile(file);
    m_navLock = true;
    m_diff->showFile(file);
    m_navLock = false;
}

namespace {

void addReviewPath(QStringList *paths, bool *openedOnly, const QTreeWidgetItem *item, const DiffDoc &doc)
{
    const int file = item->data(0, Qt::UserRole).toInt();
    if (file < 0 || file >= doc.files.size())
        return;
    paths->append(doc.files.at(file).path());
    if (!doc.files.at(file).opened)
        *openedOnly = false;
}

void collectReview(QStringList *paths, bool *openedOnly, const QTreeWidgetItem *item, const DiffDoc &doc)
{
    if (!treeRowShown(item))
        return;
    if (item->isSelected())
        addReviewPath(paths, openedOnly, item, doc);
    for (int index = 0; index < item->childCount(); ++index)
        collectReview(paths, openedOnly, item->child(index), doc);
}

QStringList reviewPaths(const QTreeWidget *tree, const DiffDoc &doc, const QPoint &pos, bool *openedOnly)
{
    QStringList paths;
    *openedOnly = true;
    QTreeWidgetItem *hit = tree->itemAt(pos);
    if (!hit)
        return paths;
    if (!hit->isSelected() || tree->selectedItems().size() < 2) {
        addReviewPath(&paths, openedOnly, hit, doc);
        return paths;
    }
    for (int index = 0; index < tree->topLevelItemCount(); ++index)
        collectReview(&paths, openedOnly, tree->topLevelItem(index), doc);
    return paths;
}

} // namespace

QAction *MainWindow::reviewMenuAction(QMenu *menu, const QPoint &pos)
{
    bool openedOnly = true;
    const QStringList paths = reviewPaths(m_tree, m_doc, pos, &openedOnly);
    if (paths.isEmpty())
        return nullptr;
    QAction *action = menu->addAction(openedOnly ? QStringLiteral("Close") : QStringLiteral("Mark as Reviewed"));
    action->setData(paths);
    return action;
}

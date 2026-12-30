// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include <QScrollBar>
#include <QTreeWidget>

bool treeRowShown(const QTreeWidgetItem *item);

void MainWindow::wireTreePin()
{
    // A user scroll is no longer the reload's own placement, so the pin stops suppressing auto-scrolls.
    connect(m_tree->verticalScrollBar(), &QScrollBar::valueChanged, this, [this] { m_treePinFile = -1; });
    connect(m_tree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem *current) {
        if (m_navLock)
            return;
        m_listBusy.start();
        openTreeItem(current);
    });
}

namespace {

QString rowPath(const QTreeWidgetItem *item)
{
    return item->data(0, kTreePathRole).toString();
}

QTreeWidgetItem *restoreRows(QTreeWidget *tree, const QStringList &keep, const QString &pinPath)
{
    QTreeWidgetItem *restored = nullptr;
    for (QTreeWidgetItem *item : tree->findItems(QStringLiteral("*"), Qt::MatchWildcard | Qt::MatchRecursive)) {
        const QString path = rowPath(item);
        if (path.isEmpty() || !treeRowShown(item))
            continue;
        if (keep.contains(path))
            item->setSelected(true);
        if (path == pinPath)
            restored = item;
    }
    return restored;
}

} // namespace

// The panel keeps its place across rebuilds, so each row carries its own path; indexes shift between loads.
TreePin MainWindow::treePin(bool project) const
{
    if (project)
        return {};
    QTreeWidgetItem *item = m_tree ? m_tree->currentItem() : nullptr;
    if (!treeRowShown(item) || item->data(0, Qt::UserRole).toInt() < 0 || rowPath(item).isEmpty())
        return {};
    return {rowPath(item), m_tree->visualItemRect(item).top()};
}

QStringList MainWindow::selectedTreePaths(bool project) const
{
    QStringList paths;
    if (!m_tree || project)
        return paths;
    for (QTreeWidgetItem *item : m_tree->selectedItems()) {
        const QString path = rowPath(item);
        if (!path.isEmpty() && treeRowShown(item))
            paths.append(path);
    }
    return paths;
}

void MainWindow::restoreTree(const QStringList &keep, const TreePin &pin, bool project)
{
    if (project || (pin.path.isEmpty() && keep.isEmpty()))
        return;
    QTreeWidgetItem *restored = restoreRows(m_tree, keep, pin.path);
    if (!restored)
        return;
    // setCurrentItem auto-scrolls, so read the row's document position first; the view sits at 0 after clear.
    QScrollBar *bar = m_tree->verticalScrollBar();
    const int docTop = m_tree->visualItemRect(restored).top() + bar->value();
    m_tree->setCurrentItem(restored, 0, QItemSelectionModel::NoUpdate);
    bar->setValue(qBound(0, docTop - pin.top, bar->maximum()));
    m_treePinFile = restored->data(0, Qt::UserRole).toInt();
}

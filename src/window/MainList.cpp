// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include <QHash>
#include <QLineEdit>
#include <QTreeWidget>

bool bodyMatches(const FileDiff &file, const QString &query, QHash<QString, QString> *cache);
bool matchesQuery(const FileDiff &file, const QString &query);
bool treeRowShown(const QTreeWidgetItem *item);

namespace {

bool narrowsList(const QString &prevQuery, const QString &prevSearch, const QString &query, const QString &search)
{
    if (prevQuery.isEmpty() && prevSearch.isEmpty())
        return false;
    return query.startsWith(prevQuery, Qt::CaseInsensitive) && search.startsWith(prevSearch, Qt::CaseInsensitive);
}

bool fileListed(const FileDiff &file, const QString &query, const QString &search, QHash<QString, QString> *cache)
{
    return matchesQuery(file, query) && bodyMatches(file, search, cache);
}

bool showChild(QTreeWidgetItem *item, const DiffDoc &doc, const QString &query, const QString &search,
               QHash<QString, QString> *cache, bool onlyVisible)
{
    if (onlyVisible && item->isHidden())
        return false;
    const int index = item->data(0, Qt::UserRole).toInt();
    const bool show = index >= 0 && index < doc.files.size() && fileListed(doc.files.at(index), query, search, cache);
    item->setHidden(!show);
    return show;
}

void showFolder(QTreeWidgetItem *folder, const DiffDoc &doc, const QString &query, const QString &search,
                QHash<QString, QString> *cache, bool onlyVisible)
{
    if (onlyVisible && folder->isHidden())
        return;
    bool any = false;
    for (int child = 0; child < folder->childCount(); ++child)
        any = showChild(folder->child(child), doc, query, search, cache, onlyVisible) || any;
    folder->setHidden(!any);
}

} // namespace

bool treeRowShown(const QTreeWidgetItem *item)
{
    return item && !item->isHidden() && !(item->parent() && item->parent()->isHidden());
}

void MainWindow::applyListFilter()
{
    const QString query = m_filter->text().trimmed();
    const QString search = m_search->text().trimmed();
    const bool onlyVisible = narrowsList(m_listQuery, m_listSearch, query, search);
    m_tree->setUpdatesEnabled(false);
    for (int row = 0; row < m_tree->topLevelItemCount(); ++row)
        showFolder(m_tree->topLevelItem(row), m_doc, query, search, &m_bodies, onlyVisible);
    m_tree->setUpdatesEnabled(true);
    m_listQuery = query;
    m_listSearch = search;
}

void MainWindow::filterTree()
{
    const bool hits = projectSearch();
    if (hits || m_hitsTree) {
        fillTree(hits);
        return;
    }
    m_navLock = true;
    applyListFilter();
    m_navLock = false;
    m_feed.start();
}

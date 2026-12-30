// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "GitRepo.hpp"
#include "MainSeen.hpp"

#include <QComboBox>
#include <QHash>
#include <QLineEdit>
#include <QSet>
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

bool fileListed(const FileDiff &file, const QString &query, const QString &search, QHash<QString, QString> *cache,
                const QSet<QString> &kept, const QHash<QString, QString> &hidden)
{
    if (fileHidden(file, hidden))
        return false;
    return kept.contains(file.path()) || (matchesQuery(file, query) && bodyMatches(file, search, cache));
}

bool showChild(QTreeWidgetItem *item, const DiffDoc &doc, const QString &query, const QString &search,
               QHash<QString, QString> *cache, const QSet<QString> &kept, const QHash<QString, QString> &hidden,
               bool onlyVisible)
{
    if (onlyVisible && item->isHidden())
        return false;
    const int index = item->data(0, Qt::UserRole).toInt();
    const bool show = index >= 0 && index < doc.files.size()
        && fileListed(doc.files.at(index), query, search, cache, kept, hidden);
    item->setHidden(!show);
    if (!show)
        item->setSelected(false);
    return show;
}

void showFolder(QTreeWidgetItem *folder, const DiffDoc &doc, const QString &query, const QString &search,
                QHash<QString, QString> *cache, const QSet<QString> &kept, const QHash<QString, QString> &hidden,
                bool onlyVisible)
{
    if (onlyVisible && folder->isHidden())
        return;
    bool any = false;
    for (int child = 0; child < folder->childCount(); ++child)
        any = showChild(folder->child(child), doc, query, search, cache, kept, hidden, onlyVisible) || any;
    folder->setHidden(!any);
    if (!any)
        folder->setSelected(false);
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
        showFolder(m_tree->topLevelItem(row), m_doc, query, search, &m_bodies, m_kept, m_hidden, onlyVisible);
    m_tree->setUpdatesEnabled(true);
    m_listQuery = query;
    m_listSearch = search;
}

void MainWindow::filterTree()
{
    m_kept.clear();
    const QString search = m_search->text().trimmed();
    if (m_mode->currentIndex() == int(DiffMode::Project) && !search.isEmpty()) {
        if (m_hitsQuery != search || m_hitsRoot != m_root || m_hitsName)
            armHits(search, false);
        fillTree(true);
        return;
    }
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

void MainWindow::revealKept(const QString &path)
{
    if (m_hitsTree) {
        if (!m_hits.contains(path))
            m_hits.append(path);
        fillTree(true);
        return;
    }
    m_listQuery.clear();
    m_listSearch.clear();
    applyListFilter();
    m_diff->setSkipped(feedSkip());
}

// Keep a navigated file listed when Filter files would hide it.
void MainWindow::keepShown(int file)
{
    if (file < 0 || file >= m_doc.files.size())
        return;
    const QString query = m_filter->text().trimmed();
    const QString search = m_search->text().trimmed();
    const FileDiff &diff = m_doc.files.at(file);
    if ((query.isEmpty() && search.isEmpty())
        || (fileListed(diff, query, search, &m_bodies, {}, m_hidden) && !m_hitsTree))
        return;
    m_kept.insert(diff.path());
    revealKept(diff.path());
}

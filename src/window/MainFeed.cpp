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
#include <QTimer>

bool bodyMatches(const FileDiff &file, const QString &query, QHash<QString, QString> *cache);
bool matchesQuery(const FileDiff &file, const QString &query);

namespace {

bool projectQuery(const QComboBox *mode, const QString &query, const QString &search)
{
    return mode->currentIndex() == int(DiffMode::Project) && (!query.isEmpty() || !search.isEmpty());
}

void skipMisses(QSet<int> *skip, const DiffDoc &doc, const QString &query, const QString &search,
                QHash<QString, QString> *bodies)
{
    for (int index = 0; index < doc.files.size(); ++index) {
        if (!matchesQuery(doc.files.at(index), query) || !bodyMatches(doc.files.at(index), search, bodies))
            skip->insert(index);
    }
}

} // namespace

void MainWindow::armFeed()
{
    m_feed.setSingleShot(true);
    m_feed.setInterval(80);
    connect(&m_feed, &QTimer::timeout, this, [this] {
        if (!m_diff)
            return;
        m_diff->setSkipped(feedSkip());
        m_diff->setSearch(m_search->text().trimmed());
    });
}

void loadSearchBodies(DiffDoc *doc, const QString &root, const QString &search)
{
    if (search.isEmpty())
        return;
    for (FileDiff &file : doc->files)
        loadPending(&file, root);
}

// Full Project keeps the diff on the same files as the list while a filter or search is active.
QSet<int> MainWindow::feedSkip()
{
    QSet<int> skip = hiddenIndexes(m_doc, m_hidden);
    const QString query = m_filter->text().trimmed();
    const QString search = m_search->text().trimmed();
    loadSearchBodies(&m_doc, m_root, search);
    if (projectQuery(m_mode, query, search))
        skipMisses(&skip, m_doc, query, search, &m_bodies);
    for (int index = 0; index < m_doc.files.size(); ++index) {
        const FileDiff &file = m_doc.files.at(index);
        if (m_kept.contains(file.path()) && !fileHidden(file, m_hidden))
            skip.remove(index);
    }
    return skip;
}

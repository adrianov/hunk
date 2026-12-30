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

void skipSearch(QSet<int> *skip, const DiffDoc &doc, const QString &query, const QStringList &hits)
{
    const QSet<QString> found(hits.cbegin(), hits.cend());
    for (int index = 0; index < doc.files.size(); ++index) {
        const FileDiff &file = doc.files.at(index);
        if (!matchesQuery(file, query) || !found.contains(file.path()))
            skip->insert(index);
    }
}

void skipProject(QSet<int> *skip, const QComboBox *mode, const DiffDoc &doc, const QString &query, const QString &search,
                 const QStringList &hits, QHash<QString, QString> *bodies)
{
    if (!projectQuery(mode, query, search))
        return;
    if (search.isEmpty())
        skipMisses(skip, doc, query, search, bodies);
    else
        skipSearch(skip, doc, query, hits);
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

// Full Project keeps the diff on the same files as the list while a filter or search is active.
QSet<int> MainWindow::feedSkip()
{
    QSet<int> skip = hiddenIndexes(m_doc, m_hidden);
    const QString query = m_filter->text().trimmed();
    const QString search = m_search->text().trimmed();
    skipProject(&skip, m_mode, m_doc, query, search, m_hits, &m_bodies);
    for (int index = 0; index < m_doc.files.size(); ++index) {
        const FileDiff &file = m_doc.files.at(index);
        if (m_kept.contains(file.path()) && !fileHidden(file, m_hidden))
            skip.remove(index);
    }
    return skip;
}

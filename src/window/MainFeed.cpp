// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "GitRepo.hpp"
#include "MainSeen.hpp"

#include <QComboBox>
#include <QHash>
#include <QLineEdit>
#include <QSet>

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

// Full Project keeps the diff on the same files as the list while a filter or search is active.
QSet<int> MainWindow::feedSkip()
{
    QSet<int> skip = hiddenIndexes(m_doc, m_hidden);
    const QString query = m_filter->text().trimmed();
    const QString search = m_search->text().trimmed();
    if (projectQuery(m_mode, query, search))
        skipMisses(&skip, m_doc, query, search, &m_bodies);
    return skip;
}

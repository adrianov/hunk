// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "GitLife.hpp"
#include "GitRepo.hpp"
#include "MdView.hpp"

#include <QFutureWatcher>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QtConcurrent>

namespace {

DiffDoc slimLife(const DiffDoc &doc)
{
    DiffDoc slim;
    for (const FileDiff &file : doc.files) {
        FileDiff one;
        one.oldPath = file.oldPath;
        one.newPath = file.newPath;
        one.added = file.added;
        one.removed = file.removed;
        one.modified = file.modified;
        one.createdBy = file.createdBy;
        one.createdAt = file.createdAt;
        one.editedBy = file.editedBy;
        one.editedAt = file.editedAt;
        slim.files.append(one);
    }
    return slim;
}

} // namespace

void MainWindow::restoreLife(const DiffDoc &next, const GitResult &result)
{
    const DiffDoc prior = slimLife(m_doc);
    m_doc = next;
    keepOpened();
    copyLife(&m_doc, prior);
    m_dirty = lifeDirty(result.workStatus, result.untracked, result.mode == DiffMode::Staged);
}

void MainWindow::armLife()
{
    const int token = ++m_lifeGen;
    if (m_root.isEmpty() || m_doc.files.isEmpty())
        return;
    const QString root = m_root;
    const QString leftRev = m_leftRev;
    const QString rightRev = m_rightRev;
    const QSet<QString> prior = m_priorOpened;
    const QString stamp = m_appliedStamp;
    const QSet<QString> dirty = m_dirty;
    DiffDoc doc = slimLife(m_doc);
    auto *watcher = new QFutureWatcher<DiffDoc>(this);
    connect(watcher, &QFutureWatcher<DiffDoc>::finished, this, [this, watcher, token]() {
        takeLife(token, watcher->result());
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run([doc, root, leftRev, rightRev, prior, stamp, dirty]() mutable {
        fillLife(&doc, root, leftRev, rightRev, prior, stamp, dirty);
        return doc;
    }));
}

void MainWindow::takeLife(int token, const DiffDoc &doc)
{
    if (token != m_lifeGen)
        return;
    copyLife(&m_doc, doc);
    if (m_diff)
        m_diff->takeLife(m_doc);
    refreshLifeTips();
    if (m_md)
        m_md->reload(m_doc, m_root);
}

void MainWindow::refreshLifeTips()
{
    if (!m_tree)
        return;
    for (QTreeWidgetItemIterator it(m_tree); *it; ++it) {
        const int file = (*it)->data(0, Qt::UserRole).toInt();
        if (file >= 0 && file < m_doc.files.size())
            (*it)->setToolTip(0, fileTip(*it));
    }
}

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "GitDetail.hpp"
#include "LangDef.hpp"
#include "MainSeen.hpp"
#include "MdView.hpp"
#include "ReviewStore.hpp"
#include "Syntax.hpp"

#include <QCheckBox>
#include <QComboBox>

void MainWindow::showReverted(int file)
{
    FileDiff next;
    QString error;
    if (!loadReverted(m_root, m_leftRev, m_rightRev, m_doc.files.at(file), &next, &error)) {
        m_appliedStamp.clear();
        reloadQuiet();
        return;
    }
    if (next.rows.isEmpty()) {
        dropReverted(file);
        return;
    }
    paintReverted(file, next);
}

void MainWindow::paintReverted(int file, FileDiff next)
{
    next.opened = m_doc.files.at(file).opened;
    DiffDoc one;
    one.files.append(next);
    highlightDoc(&one);
    m_doc.files[file] = one.files.constFirst();
    applySeen(&m_doc, m_seen);
    m_diff->setFile(file, m_doc.files.at(file));
    m_store->sync(m_doc, m_cleanup->isChecked());
    rebuildTree();
    pushNoteKeys();
    keepApplied();
    updateStatus();
}

void MainWindow::dropReverted(int file)
{
    m_doc.files.removeAt(file);
    applySeen(&m_doc, m_seen);
    m_store->sync(m_doc, m_cleanup->isChecked());
    rebuildTree();
    if (m_doc.files.isEmpty())
        m_diff->setMessage(QStringLiteral("No changes."));
    else {
        m_diff->dropFile(file);
        m_diff->setSkipped(hiddenIndexes(m_doc, m_hidden));
    }
    m_md->dropShown(file);
    pushNoteKeys();
    keepApplied();
    updateStatus();
}

void MainWindow::keepApplied()
{
    const GitResult now =
        loadShown(m_root, static_cast<DiffMode>(m_mode->currentIndex()), m_appliedBase, m_appliedHead);
    if (now.error.isEmpty() && !now.stamp.isEmpty()) {
        m_appliedStamp = now.stamp;
        m_appliedDiff = now.diffText;
    }
    refreshLang(m_leftRev);
    refreshBlame();
    m_md->reload(m_doc, m_root);
}

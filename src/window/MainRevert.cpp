// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "GitDetail.hpp"
#include "GitRepo.hpp"
#include "LangDef.hpp"
#include "MainSeen.hpp"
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
    if (!next.binary && next.rows.isEmpty()) {
        if (!restoreProjectFile(file, next))
            dropReverted(file);
        return;
    }
    paintReverted(file, next);
}

bool MainWindow::restoreProjectFile(int file, const FileDiff &next)
{
    if (static_cast<DiffMode>(m_mode->currentIndex()) != DiffMode::Project || !next.path().isEmpty())
        return false;
    FileDiff plain;
    if (!loadWorkFile(m_root, m_doc.files.at(file).path(), &plain))
        return false;
    paintReverted(file, plain);
    return true;
}

void MainWindow::paintReverted(int file, FileDiff next)
{
    const FileDiff &was = m_doc.files.at(file);
    next.opened = was.opened;
    storeLife(&next, FileLife{was.createdBy, was.createdMail, was.createdAt, was.editedBy, was.editedMail, was.editedAt});
    DiffDoc one;
    one.files.append(next);
    highlightDoc(&one);
    m_doc.files[file] = one.files.constFirst();
    applySeen(&m_doc, m_seen);
    m_diff->setFile(file, m_doc.files.at(file));
    readyNotes();
    m_store->sync(m_doc, m_cleanup->isChecked());
    rebuildTree();
    pushNoteKeys();
    keepApplied();
    updateStatus();
    armLife();
}

void MainWindow::dropReverted(int file)
{
    m_doc.files.removeAt(file);
    applySeen(&m_doc, m_seen);
    readyNotes();
    m_store->sync(m_doc, m_cleanup->isChecked());
    rebuildTree();
    m_diff->dropFile(file);
    if (m_doc.files.isEmpty())
        m_diff->setMessage(emptyDiff());
    else
        m_diff->setSkipped(feedSkip());
    pushNoteKeys();
    keepApplied();
    updateStatus();
}

void MainWindow::keepApplied()
{
    refreshLang(m_leftRev);
    refreshBlame();
    if (m_smoke || !m_seenLoad)
        return;
    m_appliedStamp.clear();
    m_stampLoad = true;
    askLoad(true, true);
}

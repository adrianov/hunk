// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "MainRef.hpp"
#include "GitRepo.hpp"
#include "LangDef.hpp"
#include "MainSeen.hpp"
#include "ReviewStore.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QSettings>
#include <QLabel>
#include <QLineEdit>
#include <QStatusBar>
#include <QTreeWidget>

void MainWindow::rememberRoot(const QString &root)
{
    const bool switched = root != m_root;
    m_root = root;
    m_diff->setRoot(m_root);
    if (!m_smoke)
        QSettings().setValue(QStringLiteral("lastRepo"), m_root);
    rememberRecent(m_root);
    m_store->setRepo(m_root);
    if (switched) {
        dropOpened();
        loadSeen();
        dropHits();
        dropBlame();
    }
}

namespace {

void setBaseBlocked(QComboBox *base, bool blocked)
{
    base->blockSignals(blocked);
    if (base->lineEdit())
        base->lineEdit()->blockSignals(blocked);
}

} // namespace

void MainWindow::applyBases(const GitResult &result)
{
    applyPicked(static_cast<int>(result.mode));
    setBaseBlocked(m_base, true);
    setBaseBlocked(m_head, true);
    fillRefBoxes(m_base, m_head, result);
    setBaseBlocked(m_base, false);
    setBaseBlocked(m_head, false);
    const bool merge = static_cast<DiffMode>(m_mode->currentIndex()) == DiffMode::MergeRequest;
    setRefEnabled(m_base, merge);
    setRefEnabled(m_head, merge);
    armDiscardRev(result);
}

void MainWindow::showLoadError(const GitResult &result)
{
    ++m_lifeGen;
    m_doc = {};
    dropLoad();
    m_bodies.clear();
    m_title.clear();
    m_conflict.clear();
    m_drift.clear();
    m_diff->setMessage(result.error);
    m_tree->clear();
    tintRepoLabel();
    if (result.root.isEmpty()) {
        m_repoLabel->setToolTip(result.error);
        m_repoLabel->setText(result.error);
    } else {
        m_repoLabel->setToolTip(result.root);
        m_repoLabel->setText(result.root);
    }
    statusBar()->showMessage(result.error);
    emit loaded(false);
}

void MainWindow::readyNotes()
{
    for (const ReviewNote &note : m_store->notes()) {
        const int index = fileNamed(m_doc, note.path);
        if (index >= 0)
            loadPending(&m_doc.files[index], m_root);
    }
}

void MainWindow::showLoadedDiff(const GitResult &result)
{
    m_title = result.title;
    m_conflict = result.conflict;
    m_drift = result.drift;
    if (result.mode == DiffMode::Project && !m_quiet)
        dropOpened();
    restoreLife(result.doc);
    takeChangeset();
    refreshLang(result.leftRev);
    m_bodies.clear();
    applySeen(&m_doc, m_seen);
    readyNotes();
    m_store->sync(m_doc, m_cleanup->isChecked());
    rebuildTree();
    showDiff(result, m_quiet ? m_diff->scrollTop() : m_scrollKeep);
    pushNoteKeys();
    showLoadedTitle();
}

QString MainWindow::emptyDiff() const
{
    return static_cast<DiffMode>(m_mode->currentIndex()) == DiffMode::Project ? QStringLiteral("No files.")
                                                                              : QStringLiteral("No changes.");
}

void MainWindow::showDiff(const GitResult &result, int scroll)
{
    m_diff->setRevs(result.leftRev, result.rightRev);
    if (m_doc.files.isEmpty()) {
        m_diff->setMessage(emptyDiff());
        return;
    }
    QString anchor;
    int anchorOffset = 0;
    if (m_quiet) {
        int top = -1;
        anchor = m_diff->visiblePath(&top);
        if (top < 0)
            anchor.clear();
        else
            anchorOffset = scroll - top;
    }
    m_diff->setDoc(m_doc, feedSkip(), anchor, anchorOffset);
    if (anchor.isEmpty())
        m_diff->setScrollTop(scroll);
    refreshBlame();
}

void MainWindow::showLoadedTitle()
{
    showRepoPath();
    setWindowTitle(QStringLiteral("Hunk — ") + m_root);
    updateStatus();
    armLife();
    emit loaded(true);
}

bool MainWindow::stopForError(const GitResult &result)
{
    if (result.error.isEmpty())
        return false;
    if (!m_quiet) {
        m_appliedStamp.clear();
        showLoadError(result);
    }
    finishWatch();
    return true;
}

void MainWindow::applyWatch(const GitResult &result)
{
    if (!result.ignoredReady || result.root.isEmpty() || result.root != m_root)
        return;
    armDisk(result.ignored);
}

bool MainWindow::takeStamp(const GitResult &result)
{
    m_loading = false;
    if (!result.root.isEmpty())
        m_seenLoad = true;
    if (!m_stampOnly)
        return false;
    m_stampOnly = false;
    if (result.error.isEmpty() && !result.stamp.isEmpty()) {
        m_appliedStamp = result.stamp;
        m_appliedDiff = result.diffText;
    }
    applyWatch(result);
    finishWatch();
    return true;
}

void MainWindow::onReady(const GitResult &result)
{
    if (takeStamp(result))
        return;
    if (result.unchanged) {
        applyWatch(result);
        finishWatch();
        return;
    }
    if (stopForError(result))
        return;
    if (!result.root.isEmpty())
        rememberRoot(result.root);
    applyBases(result);
    m_appliedBase = result.baseRef;
    m_appliedHead = result.headRef;
    m_appliedStamp = result.stamp;
    if (sameDiff(result)) {
        refreshSameDiff(result);
    } else if (!holdQuietDiff(result)) {
        applyFreshDiff(result);
    }
    applyWatch(result);
    finishWatch();
}

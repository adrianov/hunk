// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "I18nKey.hpp"
#include "MainRef.hpp"
#include "GitRepo.hpp"
#include "RubyDetail.hpp"

#include <QComboBox>
#include <QDir>
#include <QGuiApplication>
#include <QLabel>
#include <QLineEdit>
#include <QStatusBar>

namespace {

bool editingRef(const QComboBox *box)
{
    return box->hasFocus() || (box->lineEdit() && box->lineEdit()->hasFocus());
}

} // namespace

void MainWindow::applyPicked(int mode)
{
    if (!m_mode || mode < 0 || mode >= m_mode->count())
        return;
    if (mode != m_mode->currentIndex()) {
        if (m_heldMode < 0)
            m_heldMode = m_mode->currentIndex();
        m_keepMode = false;
        m_mode->blockSignals(true);
        m_mode->setCurrentIndex(mode);
        m_mode->blockSignals(false);
    }
    const bool merge = mode == static_cast<int>(DiffMode::MergeRequest);
    setRefEnabled(m_base, merge);
    setRefEnabled(m_head, merge);
}

int MainWindow::loadMode(bool pick) const
{
    return pick && m_heldMode >= 0 ? m_heldMode : m_mode->currentIndex();
}

void MainWindow::startLoad(const QString &path)
{
    const bool pick = m_pickMode;
    m_pickMode = false;
    const auto mode = static_cast<DiffMode>(loadMode(pick));
    const bool merge = mode == DiffMode::MergeRequest;
    setRefEnabled(m_base, merge);
    setRefEnabled(m_head, merge);
    m_loading = true;
    const bool sameRoot = !m_watchRoot.isEmpty() && QDir::cleanPath(path) == m_watchRoot;
    const bool listIgnored = m_diskGap || !sameRoot;
    QString base;
    QString head;
    bool follow = true;
    takeRefs(&m_typedRefs, m_base->currentText().trimmed(), m_head->currentText().trimmed(), m_appliedBase, m_appliedHead,
             &base, &head, &follow);
    m_git->load(path, mode, base, head, m_appliedStamp, m_quiet, listIgnored, follow, pick,
                sameRoot ? m_doc.files : QList<FileDiff>{});
}

void MainWindow::askLoad(bool keepScroll, bool quiet)
{
    rubyForgetLines();
    const QString path = m_root.isEmpty() ? m_startPath : m_root;
    i18nForget(path);
    if (path.isEmpty())
        return;
    m_scrollKeep = keepScroll ? m_diff->scrollTop() : 0;
    m_quiet = quiet;
    m_stampOnly = m_stampLoad;
    m_stampLoad = false;
    if (!quiet) {
        tintRepoLabel();
        m_repoLabel->setText(QStringLiteral("Loading…"));
        m_diff->setMessage(QStringLiteral("Loading…"));
        statusBar()->showMessage(QStringLiteral("Loading…"));
    }
    startLoad(path);
}

void MainWindow::reload(bool keepScroll)
{
    m_watch.stop();
    askLoad(keepScroll, false);
}

// Loading stages replace the plain Loading text; the loader filters quiet and
// superseded loads, so whatever arrives here is worth showing.
void MainWindow::showLoadProgress(const QString &text)
{
    m_repoLabel->setText(text);
    statusBar()->showMessage(text);
}

void MainWindow::reloadQuiet()
{
    if (m_smoke || !m_seenLoad)
        return;
    if (editingRef(m_base) || editingRef(m_head)) {
        scheduleWatch();
        return;
    }
    if (m_loading) {
        m_watchAgain = true;
        return;
    }
    askLoad(true, true);
}

void MainWindow::scheduleWatch(int msec)
{
    if (m_smoke || m_root.isEmpty() || QGuiApplication::applicationState() != Qt::ApplicationActive)
        return;
    m_watch.setInterval(msec);
    m_watch.start();
}

void MainWindow::finishWatch()
{
    if (m_watchAgain) {
        m_watchAgain = false;
        reloadQuiet();
        return;
    }
    if (!m_diskGap)
        return;
    if (m_gapLeft <= 0) {
        m_diskGap = false;
        return;
    }
    --m_gapLeft;
    scheduleWatch(1000);
}

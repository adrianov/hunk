// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "GitRepo.hpp"

#include <QTimer>
#include <memory>
#include <utility>

bool MainWindow::listBusy() const
{
    return m_listBusy.isValid() && m_listBusy.elapsed() < 1200;
}

void GitResultDeleter::operator()(GitResult *result) const
{
    delete result;
}

// A live reload that lands while the user is still reading would re-render the whole pane
// under the pointer; hold it and apply when the input stops for a moment.
bool MainWindow::holdQuietDiff(const GitResult &result)
{
    if (!m_quiet || (!m_diff->interacting() && !listBusy()))
        return false;
    m_deferred.reset(new GitResult(result));
    QTimer::singleShot(300, this, &MainWindow::applyDeferred);
    return true;
}

void MainWindow::applyDeferred()
{
    if (!m_deferred)
        return;
    if (!m_quiet) {
        // A user-initiated load took over; its result supersedes the held one.
        m_deferred.reset();
        return;
    }
    if (m_diff->interacting() || listBusy()) {
        QTimer::singleShot(300, this, &MainWindow::applyDeferred);
        return;
    }
    const GitResult held = std::move(*m_deferred);
    m_deferred.reset();
    m_appliedDiff = held.diffText;
    showLoadedDiff(held);
}

namespace {

bool sameProject(const DiffDoc &shown, const DiffDoc &next)
{
    if (shown.files.size() != next.files.size())
        return false;
    for (int index = 0; index < shown.files.size(); ++index) {
        const FileDiff &left = shown.files.at(index);
        const FileDiff &right = next.files.at(index);
        if (left.path() != right.path() || left.modified != right.modified || left.adds != right.adds
            || left.dels != right.dels)
            return false;
    }
    return true;
}

} // namespace

bool MainWindow::sameDiff(const GitResult &result) const
{
    if (result.mode == DiffMode::Project)
        return m_quiet && result.error.isEmpty() && sameProject(m_doc, result.doc);
    return m_quiet && result.error.isEmpty() && result.diffText == m_appliedDiff && result.title == m_title;
}

// The reload agrees with what is on screen, so any held doc is stale; drop it and
// refresh the drift and conflict badges from the fresh result.
void MainWindow::refreshSameDiff(const GitResult &result)
{
    m_deferred.reset();
    m_drift = result.drift;
    m_conflict = result.conflict;
    seedModified(&m_doc, m_root);
    updateStatus();
    armLife();
}

// A freshly loaded diff replaces any held one: what just loaded is what was asked for.
void MainWindow::applyFreshDiff(const GitResult &result)
{
    m_deferred.reset();
    m_appliedDiff = result.diffText;
    showLoadedDiff(result);
}

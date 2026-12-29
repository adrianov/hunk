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

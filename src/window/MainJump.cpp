// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "GitText.hpp"
#include "MainSeen.hpp"
#include "MdView.hpp"
#include "ReviewStore.hpp"

#include <QCheckBox>
#include <QLineEdit>

namespace {

int matchRow(const FileDiff &file, const QString &query, bool *oldSide)
{
    *oldSide = false;
    if (query.isEmpty())
        return -1;
    for (int index = 0; index < file.rows.size(); ++index) {
        const DiffRow &row = file.rows.at(index);
        if (row.rightNum > 0 && row.rightText.contains(query, Qt::CaseInsensitive))
            return index;
        if (row.leftNum > 0 && row.leftText.contains(query, Qt::CaseInsensitive)) {
            *oldSide = true;
            return index;
        }
    }
    return -1;
}

int openedFile(const DiffDoc &doc, const QString &path, bool prior)
{
    if (!prior)
        return fileNamed(doc, path);
    for (int index = 0; index < doc.files.size(); ++index) {
        if (doc.files.at(index).oldPath == path)
            return index;
    }
    return fileNamed(doc, path);
}

} // namespace

bool loadPrior(const QString &root, const QString &rev, const QString &path, FileDiff *file)
{
    if (!file || root.isEmpty() || path.isEmpty())
        return false;
    const SideText side = loadSide(root, rev, path);
    if (side.missing)
        return false;
    *file = unchangedFile(path, side.lines);
    file->opened = true;
    seedModified(file, root);
    return true;
}

void MainWindow::keepOpened()
{
    QStringList still;
    for (const QString &path : m_opened) {
        if (const int found = fileNamed(m_doc, path); found >= 0) {
            still.append(path);
            if (!m_doc.files.at(found).opened)
                m_priorOpened.remove(path);
            continue;
        }
        FileDiff plain;
        const bool prior = m_priorOpened.contains(path);
        const bool loaded = prior ? loadPrior(m_root, m_leftRev, path, &plain) : loadPlain(m_root, path, &plain);
        if (!loaded) {
            m_priorOpened.remove(path);
            continue;
        }
        m_doc.files.append(plain);
        still.append(path);
    }
    m_opened = still;
    fillDirFiles();
}

int MainWindow::takeOpened(const QString &path, const FileDiff &plain, bool prior)
{
    if (!m_opened.contains(path))
        m_opened.append(path);
    if (prior)
        m_priorOpened.insert(path);
    else
        m_priorOpened.remove(path);
    m_doc.files.append(plain);
    return m_doc.files.size() - 1;
}

int MainWindow::plainIndex(const QString &path)
{
    if (path.isEmpty() || m_root.isEmpty())
        return -1;
    const int found = fileNamed(m_doc, path);
    if (found >= 0)
        return found;
    FileDiff plain;
    return loadPlain(m_root, path, &plain) ? takeOpened(path, plain, false) : -1;
}

// Previous-revision text, so a left-pane jump still opens a definition the worktree may have lost.
int MainWindow::priorIndex(const QString &path)
{
    if (path.isEmpty() || m_root.isEmpty())
        return -1;
    const int found = fileNamed(m_doc, path);
    if (found >= 0)
        return found;
    FileDiff plain;
    return loadPrior(m_root, m_leftRev, path, &plain) ? takeOpened(path, plain, true) : -1;
}

void MainWindow::finishClose(int listed)
{
    showPlain();
    if (m_doc.files.isEmpty())
        m_diff->setMessage(QStringLiteral("No changes."));
    showListed(listed);
    m_store->sync(m_doc, m_cleanup->isChecked());
    updateStatus();
}

void MainWindow::closeOpened(int file)
{
    const QString folder = m_doc.files.at(file).folder();
    const int next = nextListed(file);
    m_opened.removeAll(m_doc.files.at(file).path());
    m_priorOpened.remove(m_doc.files.at(file).path());
    m_doc.files.removeAt(file);
    forgetDir(folder);
    finishClose(next - (next > file));
}

void MainWindow::showPlain()
{
    rebuildTree();
    m_diff->setDoc(m_doc, m_leftLabel, m_rightLabel, hiddenIndexes(m_doc, m_hidden));
    m_md->reload(m_doc, m_root);
    armLife();
}

void MainWindow::openHit(const QString &path)
{
    const int before = m_doc.files.size();
    const int file = plainIndex(path);
    if (file < 0)
        return;
    if (file >= before)
        showPlain();
    else if (fileHidden(m_doc.files.at(file), m_hidden))
        revealReviewed(file);
    bool oldSide = false;
    const int row = matchRow(m_doc.files.at(file), m_search->text().trimmed(), &oldSide);
    if (row >= 0)
        m_diff->showRow(file, row, oldSide);
    else
        m_diff->showFile(file);
    selectTreeFile(file);
    m_md->track(file, m_doc, m_root);
}

void MainWindow::showAt(int file, int line, bool prior)
{
    bool oldSide = false;
    const int row = rowForLine(m_doc.files.at(file), line, &oldSide, prior);
    if (row >= 0)
        m_diff->showRow(file, row, oldSide);
    else
        m_diff->showFile(file);
    selectTreeFile(file);
}

void MainWindow::openDefinition(const QString &path, int line, bool prior)
{
    if (line <= 0)
        return;
    const int before = m_doc.files.size();
    int file = openedFile(m_doc, path, prior);
    // A previous-revision hit opens that revision, including a file the changeset does not list.
    if (file < 0)
        file = prior ? priorIndex(path) : plainIndex(path);
    if (file < 0)
        return;
    if (file >= before)
        showPlain();
    else if (fileHidden(m_doc.files.at(file), m_hidden))
        revealReviewed(file);
    showAt(file, line, prior);
}

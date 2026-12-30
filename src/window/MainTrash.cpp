// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QStatusBar>
#include <QTreeWidget>

bool fileMenuHit(const QTreeWidgetItem *hit);

bool fileMenuHit(const QTreeWidgetItem *hit)
{
    if (!hit)
        return false;
    if (hit->data(0, Qt::UserRole).toInt() >= 0)
        return true;
    return !hit->data(0, Qt::UserRole + 3).toString().isEmpty();
}

namespace {

// Move every listed file to the Finder trash; folder rows and vanished paths skip.
// Returns the count that failed so the caller can report a partial move.
int trashListed(const QString &listed, const QString &root)
{
    int failed = 0;
    const QDir dir(root);
    for (const QString &path : listed.split(QLatin1Char('\n'))) {
        if (path.isEmpty())
            continue;
        const QString full = QDir::cleanPath(dir.filePath(path));
        QString inTrash;
        if (!QFileInfo(full).isFile() || !QFile::moveToTrash(full, &inTrash))
            ++failed;
    }
    return failed;
}

} // namespace

void MainWindow::takeTrash(const QString &path)
{
    const int failed = trashListed(path, m_root);
    if (failed > 0) {
        statusBar()->showMessage(tr("Could not move %1 file(s) to the trash.").arg(failed));
        return;
    }
    // Quiet anchored reload: the visible file stays put, and one moved away hands
    // its place to the neighbour instead of dropping the view on the list top.
    if (m_loading) {
        m_watchAgain = true;
        return;
    }
    askLoad(true, true);
}

// "Move to Trash" belongs on file rows only; folder rows and hits carry no file.
void addTrashAction(QMenu *menu, const QTreeWidgetItem *hit)
{
    if (!fileMenuHit(hit))
        return;
    menu->addAction(QStringLiteral("Move to Trash"))->setObjectName(QLatin1String("trash"));
}

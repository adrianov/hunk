// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "DiffCanvas.hpp"
#include "GitBlame.hpp"
#include "PicRead.hpp"

#include <QFutureWatcher>
#include <QMenu>
#include <QSettings>
#include <QTreeWidget>
#include <QtConcurrent>

namespace {

bool fileMenuHit(const QTreeWidgetItem *hit)
{
    if (!hit)
        return false;
    if (hit->data(0, Qt::UserRole).toInt() >= 0)
        return true;
    return !hit->data(0, Qt::UserRole + 3).toString().isEmpty();
}

QString blamePath(const QTreeWidgetItem *hit, const QString &path)
{
    if (!fileMenuHit(hit) || path.isEmpty() || path.contains(QLatin1Char('\n')))
        return {};
    return path;
}

QSet<QString> docPaths(const DiffDoc &doc)
{
    QSet<QString> paths;
    for (const FileDiff &file : doc.files)
        paths.insert(file.path());
    return paths;
}

} // namespace

QAction *MainWindow::blameMenuAction(QMenu *menu, const QPoint &pos, const QString &path)
{
    const QString file = blamePath(m_tree->itemAt(pos), path);
    if (file.isEmpty() || !m_diff)
        return nullptr;
    const bool on = m_blameWant.contains(file);
    QAction *action = menu->addAction(on ? QStringLiteral("Hide Git Blame") : QStringLiteral("Show Git Blame"));
    action->setData(file);
    return action;
}

void MainWindow::takeBlame(QAction *action)
{
    if (!action || !m_diff)
        return;
    toggleBlame(action->data().toString());
}

void MainWindow::keepWritten(const QStringList &paths)
{
    if (!m_smoke)
        QSettings().setValue(QStringLiteral("writtenFiles"), paths);
}

void MainWindow::keepBlame()
{
    if (!m_smoke)
        QSettings().setValue(QStringLiteral("blameFiles"), QStringList(m_blameWant.begin(), m_blameWant.end()));
}

void MainWindow::keepBlameWidth(int width)
{
    if (!m_smoke)
        QSettings().setValue(QStringLiteral("blameWidth"), width);
}

void MainWindow::loadBlameWidth()
{
    m_diff->setBlameWidth(QSettings().value(QStringLiteral("blameWidth"), 0).toInt());
    connect(m_diff, &DiffCanvas::blameWidthChanged, this, &MainWindow::keepBlameWidth);
}

void MainWindow::wireAlign()
{
    connect(m_diff, &DiffCanvas::writtenChanged, this, &MainWindow::keepWritten);
    if (m_smoke)
        return;
    m_diff->setWritten(QSettings().value(QStringLiteral("writtenFiles")).toStringList());
    const QStringList blame = QSettings().value(QStringLiteral("blameFiles")).toStringList();
    m_blameWant = QSet<QString>(blame.begin(), blame.end());
    loadBlameWidth();
}

void MainWindow::toggleBlame(const QString &path)
{
    if (path.isEmpty() || !m_diff)
        return;
    if (m_blameWant.contains(path)) {
        m_blameWant.remove(path);
        ++m_blameToken[path];
        m_diff->clearBlame(path);
        keepBlame();
        return;
    }
    m_blameWant.insert(path);
    keepBlame();
    armBlame(path);
}

void MainWindow::applyBlame(const QString &path, int token, const BlameSides &blame)
{
    if (m_blameToken.value(path) != token || !m_blameWant.contains(path) || !m_diff)
        return;
    if (blame.left.lines.size() <= 1 && blame.right.lines.size() <= 1) {
        m_blameWant.remove(path);
        m_diff->clearBlame(path);
        keepBlame();
        return;
    }
    m_diff->setBlame(path, blame);
}

void MainWindow::armBlame(const QString &path)
{
    if (m_root.isEmpty() || path.isEmpty() || !m_blameWant.contains(path))
        return;
    m_diff->awaitBlame(path);
    const int index = fileNamed(m_doc, path);
    if (index < 0)
        return;
    loadPending(&m_doc.files[index], m_root);
    startBlame(path, m_doc.files.at(index));
}

void MainWindow::startBlame(const QString &path, const FileDiff &file)
{
    const int token = ++m_blameToken[path];
    const QString root = m_root;
    const QString leftRev = m_leftRev;
    const QString rightRev = m_rightRev;
    const QString oldPath = file.oldPath;
    const QString newPath = file.newPath;
    const bool binary = file.binary || imageFile(file);
    auto *watcher = new QFutureWatcher<BlameSides>(this);
    connect(watcher, &QFutureWatcher<BlameSides>::finished, this, [this, watcher, token, path]() {
        applyBlame(path, token, watcher->result());
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run([root, leftRev, rightRev, oldPath, newPath, binary]() {
        return loadBlameSides(root, leftRev, rightRev, oldPath, newPath, binary);
    }));
}

void MainWindow::forgetGoneBlame()
{
    if (!m_diff)
        return;
    const QSet<QString> live = docPaths(m_doc);
    const QStringList wanted(m_blameWant.begin(), m_blameWant.end());
    for (const QString &path : wanted) {
        if (live.contains(path))
            continue;
        ++m_blameToken[path];
        m_diff->clearBlame(path);
    }
}

void MainWindow::refreshBlame()
{
    forgetGoneBlame();
    const QSet<QString> live = docPaths(m_doc);
    for (const QString &path : m_blameWant) {
        if (live.contains(path))
            armBlame(path);
    }
}

void MainWindow::dropBlame()
{
    m_blameToken.clear();
    if (m_diff)
        m_diff->clearAllBlame();
}

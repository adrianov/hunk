// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MainWindow.hpp"

#include "GitRepo.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace {

constexpr int kGapTries = 3;

QString gitSpec(const QString &root, const QString &line)
{
    const auto marker = QLatin1String("gitdir:");
    if (!line.startsWith(marker))
        return {};
    return QDir::cleanPath(QDir(root).absoluteFilePath(line.mid(marker.size()).trimmed()));
}

QString readGitDir(const QString &root, const QString &dot)
{
    QFile file(dot);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return gitSpec(root, QString::fromUtf8(file.readLine()).trimmed());
}

QString gitDirOf(const QString &root)
{
    const QString dot = root + QStringLiteral("/.git");
    if (QFileInfo(dot).isDir())
        return QFileInfo(dot).absoluteFilePath();
    return readGitDir(root, dot);
}

QString refsPathOf(const QString &git)
{
    return git.isEmpty() ? QString() : git + QStringLiteral("/refs");
}

bool isRefsPath(const QString &git, const QString &path)
{
    const QString refs = refsPathOf(git);
    return !refs.isEmpty() && (path == refs || path.startsWith(refs + QLatin1Char('/')));
}

bool isWatchedGitPath(const QString &git, const QString &path)
{
    if (path == git)
        return false;
    if (git.isEmpty() || !path.startsWith(git + QLatin1Char('/')))
        return true;
    return isRefsPath(git, path);
}

QString watchSkip(const QString &git, const QString &path)
{
    return isRefsPath(git, path) ? QString() : QStringLiteral(".git");
}

void dropWatched(QFileSystemWatcher *disk)
{
    const QStringList watched = disk->directories() + disk->files();
    if (!watched.isEmpty())
        disk->removePaths(watched);
}

// Ref-bearing .git entries whose change moves a branch: HEAD and the packed table.
QStringList refWatchFiles(const QString &gitDir)
{
    QStringList files;
    for (const QString &name : {QStringLiteral("HEAD"), QStringLiteral("packed-refs")}) {
        const QString path = gitDir + QLatin1Char('/') + name;
        if (QFileInfo(path).exists())
            files << path;
    }
    return files;
}

} // namespace

void MainWindow::wireDisk()
{
    connect(&m_disk, &QFileSystemWatcher::directoryChanged, this, &MainWindow::noteDisk);
    connect(&m_disk, &QFileSystemWatcher::fileChanged, this, &MainWindow::noteDisk);
    // Loading stages ride along with the one-time wiring, next to the ready hook.
    connect(m_git, &GitRepo::progress, this, &MainWindow::showLoadProgress);
}

void MainWindow::clearDisk()
{
    dropWatched(&m_disk);
    m_gitDir.clear();
    m_watchRoot.clear();
    m_ignored.clear();
    m_diskGap = false;
    m_gapLeft = 0;
}

void MainWindow::markGap()
{
    if (m_diskGap)
        return;
    m_diskGap = true;
    m_gapLeft = kGapTries;
}

void MainWindow::armDisk(const QStringList &ignored)
{
    if (m_smoke || m_root.isEmpty())
        return;
    dropWatched(&m_disk);
    m_watchRoot = m_root;
    m_gitDir = gitDirOf(m_root);
    m_ignored = QSet<QString>(ignored.cbegin(), ignored.cend());
    const bool treeOk = watchTree();
    const bool refsOk = watchRefs();
    if (treeOk && refsOk) {
        m_diskGap = false;
        m_gapLeft = 0;
        return;
    }
    if (!m_diskGap)
        m_gapLeft = kGapTries;
    m_diskGap = true;
}

void MainWindow::noteDisk(const QString &path)
{
    if (QFileInfo(path).isDir())
        growWatched(path);
    else
        rearmGitFile(path);
    if (!m_fullDirs.isEmpty())
        armDirs();
    scheduleWatch();
}

void MainWindow::growWatched(const QString &path)
{
    if (isWatchedGitPath(m_gitDir, path) && !growDisk(path, watchSkip(m_gitDir, path)))
        markGap();
}

void MainWindow::rearmGitFile(const QString &path)
{
    // Git rewrites watched files like packed-refs through a rename, which drops the
    // watch on some platforms; re-arm so the next ref move is still reported.
    if (!m_gitDir.isEmpty() && path.startsWith(m_gitDir + QLatin1Char('/')))
        m_disk.addPath(path);
}

bool MainWindow::watchTree()
{
    const bool rootOk = m_disk.addPath(m_root);
    const bool grown = growDisk(m_root, watchSkip(m_gitDir, m_root));
    return rootOk && grown;
}

// Only the ref-bearing entries are watched. The .git directory itself moves on every
// git run (index lock churn), and reacting to that re-triggers the loads that caused it.
bool MainWindow::watchRefs()
{
    if (m_gitDir.isEmpty())
        return true;
    const bool covered = m_disk.addPaths(refWatchFiles(m_gitDir)).isEmpty();
    const QString refs = refsPathOf(m_gitDir);
    if (!QDir(refs).exists())
        return covered;
    return m_disk.addPath(refs) && growDisk(refs, watchSkip(m_gitDir, refs)) && covered;
}

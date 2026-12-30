// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"
#include "LangTune.hpp"
#include "MainWindow.hpp"

#include <QDir>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHash>
#include <QtConcurrent>

namespace {

QStringList nullPaths(const QString &out)
{
    QStringList paths = out.split(QChar(u'\0'), Qt::SkipEmptyParts);
    paths.removeIf([](const QString &path) { return path.endsWith(QLatin1Char('/')); });
    return paths;
}

QStringList gitGrepFiles(const QString &root, const QString &query)
{
    const GitCmd found = runGit(root, {QStringLiteral("grep"), QStringLiteral("-I"), QStringLiteral("-i"),
                                        QStringLiteral("-F"), QStringLiteral("-l"), QStringLiteral("--untracked"),
                                        QStringLiteral("-e"), query});
    if (found.code != 0 && found.code != 1)
        return {};
    return found.out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
}

} // namespace

QStringList grepFiles(const QString &root, const QString &query)
{
    if (root.isEmpty() || query.isEmpty())
        return {};
    QStringList hits;
    const QStringList args{QStringLiteral("-l"), QStringLiteral("-0"), QStringLiteral("-F"), QStringLiteral("-i"),
                           QStringLiteral("--hidden"), QStringLiteral("--no-config"), QStringLiteral("--no-messages"),
                           QStringLiteral("-g"), QStringLiteral("!.git/**"), QStringLiteral("-e"), query,
                           QStringLiteral("--"), QStringLiteral(".")};
    if (rgHits(root, args, &hits))
        return hits;
    return gitGrepFiles(root, query);
}

QStringList nameFiles(const QString &root, const QString &query)
{
    if (root.isEmpty() || query.isEmpty())
        return {};
    const GitCmd listed = runGit(root, {QStringLiteral("ls-files"), QStringLiteral("-z"), QStringLiteral("--cached"),
                                        QStringLiteral("--others"), QStringLiteral("--exclude-standard")});
    if (listed.code != 0)
        return {};
    QStringList paths;
    for (const QString &path : nullPaths(listed.out)) {
        if (path.contains(query, Qt::CaseInsensitive))
            paths.append(path);
    }
    return paths;
}

namespace {

bool nestedUnder(const QString &path, const QString &folder)
{
    if (folder.isEmpty())
        return path.contains(QLatin1Char('/'));
    const QString prefix = folder + QLatin1Char('/');
    return !path.startsWith(prefix) || path.mid(prefix.size()).contains(QLatin1Char('/'));
}

} // namespace

QStringList dirFiles(const QString &root, const QString &folder)
{
    if (root.isEmpty())
        return {};
    const QString glob = folder.isEmpty() ? QStringLiteral("*") : folder + QStringLiteral("/*");
    const GitCmd listed = runGit(root, {QStringLiteral("ls-files"), QStringLiteral("-z"), QStringLiteral("--cached"),
                                        QStringLiteral("--others"), QStringLiteral("--exclude-standard"),
                                        QStringLiteral("--"), glob});
    if (listed.code != 0)
        return {};
    QStringList paths = nullPaths(listed.out);
    paths.removeIf([&](const QString &path) { return nestedUnder(path, folder); });
    return paths;
}

namespace {

bool sameStamp(const QString &root, const FileDiff &prior)
{
    if (prior.modified <= 0)
        return false;
    const QFileInfo info(QDir(root).filePath(prior.path()));
    return info.exists() && info.lastModified().toMSecsSinceEpoch() == prior.modified;
}

FileDiff takePrior(const QHash<QString, FileDiff> &priors, const QString &root, const QString &path)
{
    const auto found = priors.constFind(path);
    if (found != priors.cend() && sameStamp(root, *found))
        return *found;
    FileDiff plain;
    return loadPlain(root, path, &plain) ? plain : FileDiff();
}

} // namespace

QList<FileDiff> dirPlain(const QString &root, const QString &folder, const QList<FileDiff> &prior)
{
    QHash<QString, FileDiff> priors;
    for (const FileDiff &file : prior)
        priors.insert(file.path(), file);
    QList<FileDiff> files;
    for (const QString &path : dirFiles(root, folder)) {
        FileDiff plain = takePrior(priors, root, path);
        if (!plain.path().isEmpty())
            files.append(plain);
    }
    return files;
}

void MainWindow::armHits(const QString &query, bool byName)
{
    ++m_grepGen;
    if (m_hitsQuery != query || m_hitsName != byName)
        m_hits.clear();
    m_hitsQuery = query;
    m_hitsName = byName;
    m_hitsRoot = m_root;
    if (!m_root.isEmpty())
        m_grep.start();
}

void MainWindow::armGrepTimer()
{
    m_grep.setSingleShot(true);
    m_grep.setInterval(250);
    connect(&m_grep, &QTimer::timeout, this, &MainWindow::launchHits);
}

void MainWindow::applyHits(int token, const QStringList &hits)
{
    if (token != m_grepGen)
        return;
    m_hits = hits;
    fillTree(true);
}

void MainWindow::launchHits()
{
    const QString query = m_hitsQuery;
    const QString root = m_root;
    const bool byName = m_hitsName;
    const int token = m_grepGen;
    if (query.isEmpty() || root.isEmpty())
        return;
    auto *watcher = new QFutureWatcher<QStringList>(this);
    connect(watcher, &QFutureWatcher<QStringList>::finished, this, [this, watcher, token]() {
        applyHits(token, watcher->result());
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run([root, query, byName]() {
        return byName ? nameFiles(root, query) : grepFiles(root, query);
    }));
}

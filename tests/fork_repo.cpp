// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "fork_repo.hpp"

#include "GitDetail.hpp"

#include <QDir>
#include <QFile>

namespace {

bool run(const QString &root, const QStringList &args)
{
    return runGit(root, args).code == 0;
}

bool writeAt(const QString &path, const QString &text)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return file.write(text.toUtf8()) >= 0;
}

bool commitFile(const QString &root, const QString &name, const QString &text, const QString &message)
{
    if (!writeAt(QDir(root).filePath(name), text))
        return false;
    return run(root, {QStringLiteral("add"), name})
        && run(root, {QStringLiteral("commit"), QStringLiteral("-m"), message});
}

bool gitUser(const QString &root)
{
    return run(root, {QStringLiteral("config"), QStringLiteral("user.email"), QStringLiteral("test@example.com")})
        && run(root, {QStringLiteral("config"), QStringLiteral("user.name"), QStringLiteral("Test")});
}

bool masterCommits(const QString &root)
{
    return commitFile(root, QStringLiteral("a.txt"), QStringLiteral("one\n"), QStringLiteral("start"))
        && commitFile(root, QStringLiteral("a.txt"), QStringLiteral("one\ntwo\n"), QStringLiteral("second"));
}

bool featureCommits(const QString &root)
{
    return run(root, {QStringLiteral("checkout"), QStringLiteral("-b"), QStringLiteral("epic/ai-bot")})
        && commitFile(root, QStringLiteral("a.txt"), QStringLiteral("one\ntwo\nepic\n"), QStringLiteral("epic work"))
        && run(root, {QStringLiteral("checkout"), QStringLiteral("-b"), QStringLiteral("feature/bot-notify")})
        && commitFile(root, QStringLiteral("a.txt"), QStringLiteral("one\ntwo\nepic\nfeature\n"), QStringLiteral("feature"));
}

bool advanceEpic(const QString &root)
{
    return run(root, {QStringLiteral("checkout"), QStringLiteral("epic/ai-bot")})
        && commitFile(root, QStringLiteral("a.txt"), QStringLiteral("one\ntwo\nepic\nlater\n"), QStringLiteral("epic moved"))
        && run(root, {QStringLiteral("checkout"), QStringLiteral("feature/bot-notify")});
}

bool addOrigin(const QString &root, const QString &bare)
{
    return run(root, {QStringLiteral("clone"), QStringLiteral("--bare"), root, bare})
        && run(root, {QStringLiteral("remote"), QStringLiteral("add"), QStringLiteral("origin"), bare})
        && run(root, {QStringLiteral("fetch"), QStringLiteral("origin")})
        && run(root, {QStringLiteral("symbolic-ref"), QStringLiteral("refs/remotes/origin/HEAD"),
                      QStringLiteral("refs/remotes/origin/master")});
}

} // namespace

bool makeForkRepo(const QString &root, const QString &bare)
{
    return run(root, {QStringLiteral("init"), QStringLiteral("-b"), QStringLiteral("master")}) && gitUser(root)
        && masterCommits(root) && featureCommits(root) && advanceEpic(root) && addOrigin(root, bare);
}

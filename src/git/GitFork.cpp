// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

namespace {

QString branchOf(const QString &root, const QString &head)
{
    if (head != QLatin1String("HEAD"))
        return head;
    return runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("--abbrev-ref"), QStringLiteral("HEAD")}).out.trimmed();
}

bool ownName(const QString &name, const QString &head)
{
    return name == head || name.endsWith(QLatin1Char('/') + head);
}

int peelAt(const QString &name)
{
    for (int i = name.size() - 1; i > 0; --i) {
        const QChar mark = name.at(i);
        if (mark.isDigit())
            continue;
        if (mark == QLatin1Char('~') || mark == QLatin1Char('^'))
            return i;
        return -1;
    }
    return -1;
}

QString peelRef(QString name)
{
    if (name.startsWith(QLatin1String("remotes/")))
        name = name.mid(8);
    for (int cut = peelAt(name); cut > 0; cut = peelAt(name))
        name = name.left(cut);
    return name;
}

QString cutName(const QString &line, const QString &head)
{
    const int open = line.indexOf(QLatin1Char('('));
    const int close = line.lastIndexOf(QLatin1Char(')'));
    if (open < 0 || close <= open)
        return {};
    const QString ref = peelRef(line.mid(open + 1, close - open - 1));
    return ref.isEmpty() || ownName(ref, head) ? QString() : ref;
}

QString firstCut(const QString &named, const QString &head)
{
    for (const QString &line : named.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QString ref = cutName(line, head);
        if (!ref.isEmpty())
            return ref;
    }
    return {};
}

GitCmd nameCommits(const QString &root, const QString &head, const QByteArray &commits)
{
    return runGit(root,
                  {QStringLiteral("name-rev"), QStringLiteral("--annotate-stdin"),
                   QStringLiteral("--refs=refs/heads/*"), QStringLiteral("--refs=refs/remotes/*"),
                   QStringLiteral("--exclude=refs/heads/") + head,
                   QStringLiteral("--exclude=refs/remotes/*/") + head},
                  commits);
}

QString namedCut(const QString &root, const QString &head, const QString &point)
{
    const GitCmd list = runGit(root, {QStringLiteral("rev-list"), QStringLiteral("--first-parent"),
                                      point + QStringLiteral("..") + head});
    if (list.code != 0 || list.out.trimmed().isEmpty())
        return {};
    const GitCmd named = nameCommits(root, head, list.out.toUtf8());
    return named.code == 0 ? firstCut(named.out, head) : QString();
}

} // namespace

QString forkLabel(const QString &root, const QString &headRef)
{
    const QString parent = parentRef(root);
    if (parent.isEmpty())
        return {};
    const QString head = branchOf(root, headRef.trimmed().isEmpty() ? QStringLiteral("HEAD") : headRef.trimmed());
    if (head.isEmpty() || head == QLatin1String("HEAD"))
        return {};
    const GitCmd base = runGit(root, {QStringLiteral("merge-base"), parent, head});
    if (base.code != 0)
        return {};
    return namedCut(root, head, base.out.trimmed());
}

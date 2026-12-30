// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

#include <QSet>

namespace {

QString upstreamOf(const QString &root, const QString &ref)
{
    const GitCmd upstream = runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("--abbrev-ref"),
                                          ref + QStringLiteral("@{upstream}")});
    if (upstream.code != 0)
        return {};
    const QString name = upstream.out.trimmed();
    if (name.isEmpty() || name.contains(QLatin1String("@{")))
        return {};
    return name;
}

QString originHead(const QString &root)
{
    const GitCmd origin = runGit(root, {QStringLiteral("rev-parse"), QStringLiteral("--abbrev-ref"),
                                        QStringLiteral("origin/HEAD")});
    if (origin.code != 0)
        return {};
    const QString name = origin.out.trimmed();
    if (name.isEmpty() || name.contains(QLatin1String("@{")))
        return {};
    return name;
}

// Base candidates, checking existence in one listing instead of one probe per name.
void addKnownBases(const QSet<QString> &known, QStringList *bases)
{
    const QStringList candidates{QStringLiteral("origin/main"), QStringLiteral("main"),
                                 QStringLiteral("origin/master"), QStringLiteral("master")};
    for (const QString &candidate : candidates) {
        if (!bases->contains(candidate) && known.contains(candidate))
            bases->push_back(candidate);
    }
}

QSet<QString> listedRefs(const QString &root)
{
    const GitCmd refs = runGit(root, {QStringLiteral("for-each-ref"), QStringLiteral("--format=%(refname:short)"),
                                      QStringLiteral("refs/heads"), QStringLiteral("refs/remotes")});
    QSet<QString> known;
    if (refs.code == 0) {
        const QStringList rows = refs.out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString &row : rows)
            known.insert(row.trimmed());
    }
    return known;
}

// Upstream first, then the known base candidates that exist.
void resolveBases(GitFacts &facts)
{
    if (!facts.upstream.isEmpty())
        facts.bases << facts.upstream;
    addKnownBases(listedRefs(facts.root), &facts.bases);
    facts.parent = facts.origin.isEmpty() ? facts.bases.value(0) : facts.origin;
}

// The parent commit id and the merge base of parent and head.
void resolveParent(GitFacts &facts)
{
    const GitCmd id = runGit(facts.root, {QStringLiteral("rev-parse"), QStringLiteral("--verify"),
                                          QStringLiteral("--quiet"), facts.parent});
    facts.parentCommit = id.code == 0 ? id.out.trimmed() : QString();
    const GitCmd base = runGit(facts.root, {QStringLiteral("merge-base"), facts.parent, facts.head});
    facts.point = base.code == 0 ? base.out.trimmed() : QString();
}

} // namespace

// One snapshot of the parent, base candidates, and branching point of `headRef`.
// A load resolves these once instead of re-spawning git in every helper.
GitFacts gitFacts(const QString &root, const QString &headRef, const QString &branch)
{
    GitFacts facts;
    facts.root = root;
    facts.head = headRef.trimmed().isEmpty() ? QStringLiteral("HEAD") : headRef.trimmed();
    facts.branch = branch;
    facts.origin = originHead(root);
    facts.upstream = upstreamOf(root, QStringLiteral("HEAD"));
    resolveBases(facts);
    if (!facts.parent.isEmpty())
        resolveParent(facts);
    facts.valid = !root.isEmpty();
    return facts;
}

QString parentRef(const QString &root, const GitFacts *facts)
{
    if (facts && facts->valid && facts->root == root)
        return facts->parent;
    const QString origin = originHead(root);
    return origin.isEmpty() ? baseRefs(root).value(0) : origin;
}

QStringList baseRefs(const QString &root, const GitFacts *facts)
{
    if (facts && facts->valid && facts->root == root)
        return facts->bases;
    const GitFacts local = gitFacts(root, QStringLiteral("HEAD"), QString());
    return local.bases;
}

QStringList baseChoices(const QString &root, const QString &headRef, const GitFacts *facts)
{
    QStringList bases{branchPointLabel(root, headRef, facts)};
    for (const QString &name : baseRefs(root, facts)) {
        if (!bases.contains(name))
            bases << name;
    }
    return bases;
}

QString branchPoint(const QString &root, const QString &headRef, const GitFacts *facts)
{
    const QString head = headRef.trimmed().isEmpty() ? QStringLiteral("HEAD") : headRef.trimmed();
    if (facts && facts->valid && facts->root == root && facts->head == head)
        return facts->point;
    const QString parent = parentRef(root, facts);
    if (parent.isEmpty())
        return {};
    const GitCmd base = runGit(root, {QStringLiteral("merge-base"), parent, head});
    return base.code == 0 ? base.out.trimmed() : QString();
}

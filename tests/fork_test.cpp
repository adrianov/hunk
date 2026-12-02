// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "fork_repo.hpp"

#include "GitDetail.hpp"

#include <QDebug>
#include <QDir>
#include <QTemporaryDir>

namespace {

int g_fails = 0;

void check(bool ok, const char *text, int line)
{
    if (ok)
        return;
    qCritical() << "fail" << text << "at" << line;
    ++g_fails;
}

#define CHECK(cond) check(static_cast<bool>(cond), #cond, __LINE__)

bool isParentCut(const QString &label)
{
    return label == QLatin1String("epic/ai-bot") || label == QLatin1String("origin/epic/ai-bot");
}

void runChecks(const QString &root)
{
    CHECK(isParentCut(forkLabel(root, QStringLiteral("HEAD"))));
    CHECK(isParentCut(branchPointLabel(root, QStringLiteral("HEAD"))));
}

QString prepRepo(QTemporaryDir *dir)
{
    const QString root = QDir(dir->path()).filePath(QStringLiteral("work"));
    if (!dir->isValid() || !QDir().mkpath(root))
        return {};
    return makeForkRepo(root, QDir(dir->path()).filePath(QStringLiteral("origin.git"))) ? root : QString();
}

} // namespace

int main()
{
    QTemporaryDir dir;
    const QString root = prepRepo(&dir);
    CHECK(!root.isEmpty());
    if (!root.isEmpty())
        runChecks(root);
    if (g_fails)
        qCritical() << g_fails << "failures";
    return g_fails == 0 ? 0 : 1;
}

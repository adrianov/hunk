// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

namespace {

void addPat(QStringList *args, const QString &pat)
{
    if (!pat.isEmpty())
        *args << QStringLiteral("-e") << pat;
}

QStringList grepWorkArgs(const QStringList &names)
{
    QStringList args{QStringLiteral("grep"), QStringLiteral("-I"), QStringLiteral("-F"), QStringLiteral("-w"),
                     QStringLiteral("-l"), QStringLiteral("-z"), QStringLiteral("--untracked")};
    for (const QString &name : names)
        langAddGrep(&args, name);
    addPat(&args, QStringLiteral("define_method"));
    args << QStringLiteral("--") << QStringLiteral(".");
    langAddSkip(&args);
    return args;
}

void takePaths(const QByteArray &raw, QStringList *paths)
{
    for (const QByteArray &part : raw.split('\0')) {
        if (!part.isEmpty())
            paths->append(QString::fromUtf8(part));
    }
}

} // namespace

void langAddGrep(QStringList *args, const QString &name)
{
    addPat(args, name);
    addPat(args, langPredStem(name));
    const int cut = name.lastIndexOf(QLatin1String("::"));
    if (cut >= 0)
        addPat(args, name.mid(cut + 2));
}

bool workHits(const QString &root, const QStringList &names, QStringList *paths)
{
    if (root.isEmpty() || names.isEmpty() || !paths)
        return false;
    QByteArray raw;
    const int code = gitBytes(root, grepWorkArgs(names), {}, &raw);
    if (code != 0 && code != 1)
        return false;
    takePaths(raw, paths);
    return true;
}

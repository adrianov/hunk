// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitDetail.hpp"

#include "DiffDetail.hpp"
#include "DiffParse.hpp"
#include "GitText.hpp"

namespace {

QStringList diffArgs(const QString &leftRev, const QString &rightRev, const FileDiff &file)
{
    QStringList args{QStringLiteral("diff"),
                     QStringLiteral("-w"),
                     QStringLiteral("-W"),
                     QStringLiteral("--no-prefix"),
                     QStringLiteral("--find-renames"),
                     QStringLiteral("--diff-algorithm=histogram"),
                     leftRev,
                     QStringLiteral("--"),
                     revPath(file, true)};
    if (rightRev == QLatin1String(":"))
        args.insert(1, QStringLiteral("--cached"));
    if (revPath(file, false) != args.constLast())
        args << revPath(file, false);
    return args;
}

FileDiff addedFile(const QString &path, const QStringList &lines)
{
    FileDiff file;
    file.oldPath = QStringLiteral("/dev/null");
    file.newPath = path;
    file.added = true;
    file.adds = lines.size();
    for (int index = 0; index < lines.size(); ++index) {
        DiffRow row;
        row.kind = RowKind::Add;
        row.rightNum = index + 1;
        row.rightText = expandTabs(lines.at(index));
        file.rows.append(row);
    }
    return file;
}

bool loadAdded(const QString &root, const QString &rightRev, const FileDiff &prior, FileDiff *out)
{
    const SideText right = loadSide(root, rightRev, revertPath(prior));
    if (!right.missing) {
        *out = addedFile(revertPath(prior), right.lines);
        packJs(out);
    }
    seedModified(out, root);
    return true;
}

bool loadTracked(const QString &root, const QString &leftRev, const QString &rightRev, const FileDiff &prior,
                 FileDiff *out, QString *error)
{
    const GitCmd diff = runGit(root, diffArgs(leftRev, rightRev, prior));
    if (diff.code != 0) {
        *error = diff.err.isEmpty() ? QStringLiteral("git diff failed") : diff.err;
        return false;
    }
    const DiffDoc doc = parseDiff(diff.out);
    if (doc.files.isEmpty())
        return true;
    *out = doc.files.constFirst();
    fillGaps(out, loadSide(root, leftRev, revPath(*out, true)).lines,
             loadSide(root, rightRev, revPath(*out, false)).lines);
    seedModified(out, root);
    return true;
}

} // namespace

bool loadReverted(const QString &root, const QString &leftRev, const QString &rightRev, const FileDiff &prior,
                  FileDiff *out, QString *error)
{
    *out = {};
    if (prior.added)
        return loadAdded(root, rightRev, prior, out);
    return loadTracked(root, leftRev, rightRev, prior, out, error);
}

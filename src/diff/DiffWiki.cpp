// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffWiki.hpp"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QUrl>

namespace {

// The `[[...]]` span holding the column, with the target inside it.
QString spanTarget(const QString &text, int column)
{
    for (int at = text.indexOf(QStringLiteral("[[")); at >= 0; at = text.indexOf(QStringLiteral("[["), at + 2)) {
        const int end = text.indexOf(QStringLiteral("]]"), at + 2);
        if (end < 0)
            return {};
        if (at <= column && column <= end + 1)
            return text.mid(at + 2, end - at - 2);
    }
    return {};
}

// Direct candidates: the target beside the document and from the root. A
// target that names no extension resolves as a note, so it gains .md.
QStringList directTargets(const QString &target)
{
    const QString named = QFileInfo(target).suffix().isEmpty()
        ? target + QStringLiteral(".md")
        : target;
    return QStringList{named, QLatin1Char('/') + named};
}

// The first candidate that is a file under the root.
QString directFile(const QString &root, const QString &doc, const QString &target)
{
    for (const QString &candidate : directTargets(target)) {
        const QString rel = QUrl::fromLocalFile(QLatin1Char('/') + doc).resolved(QUrl(candidate)).path().mid(1);
        if (!rel.startsWith(QLatin1String("../")) && QFileInfo(QDir(root).filePath(rel)).isFile())
            return rel;
    }
    return {};
}

} // namespace

QString wikiTarget(const QString &text, int column)
{
    QString target = spanTarget(text, column).trimmed();
    if (target.isEmpty())
        return {};
    target = target.section(QLatin1Char('|'), 0, 0); // [[Note|alias]]
    target = target.section(QLatin1Char('#'), 0, 0); // [[Note#Heading]]
    return target.trimmed();
}

// The first file under the root whose name matches, so a folder prefix stays
// optional and Obsidian's vault-wide links resolve. A name without an
// extension matches notes only.
QString walkFile(const QString &root, const QString &wanted)
{
    const QString named = QFileInfo(wanted).suffix().isEmpty()
        ? wanted + QStringLiteral(".md")
        : wanted;
    QDirIterator walk(root, QDir::Files | QDir::Readable, QDirIterator::Subdirectories);
    while (walk.hasNext()) {
        const QString path = walk.next();
        if (QFileInfo(path).fileName().compare(named, Qt::CaseInsensitive) == 0)
            return QDir(root).relativeFilePath(path);
    }
    return {};
}

QString wikiResolve(const QString &root, const QString &doc, const QString &target)
{
    if (target.isEmpty() || root.isEmpty())
        return {};
    if (const QString direct = directFile(root, doc, target); !direct.isEmpty())
        return direct;
    return walkFile(root, QFileInfo(target).fileName());
}

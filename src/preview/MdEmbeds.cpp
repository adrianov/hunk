// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MdEmbeds.hpp"

#include "DiffWiki.hpp"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QUrl>

namespace {

// Picture extensions that draw inline. Keep in step with knownImage in
// PicLoad.cpp, which adds the runtime QImageReader formats.
bool drawnImage(const QString &path)
{
    static const QSet<QString> drawn{QStringLiteral("png"),  QStringLiteral("jpg"),  QStringLiteral("jpeg"),
                                     QStringLiteral("gif"),  QStringLiteral("webp"), QStringLiteral("bmp"),
                                     QStringLiteral("tif"),  QStringLiteral("tiff"), QStringLiteral("svg"),
                                     QStringLiteral("avif")};
    return drawn.contains(QFileInfo(path).suffix().toLower());
}

// The img src for a resolved embed: the picture relative to the note, like any
// markdown image, with the characters cmark would eat escaped.
QString embedSrc(const QString &resolved, const QString &root, const QString &dir)
{
    QString url;
    const QString path = QDir(dir).relativeFilePath(QDir(root).filePath(resolved));
    for (const QChar ch : path) {
        if (ch == QLatin1Char(' '))
            url += QStringLiteral("%20");
        else if (ch == QLatin1Char('('))
            url += QStringLiteral("%28");
        else if (ch == QLatin1Char(')'))
            url += QStringLiteral("%29");
        else if (ch == QLatin1Char('"'))
            url += QStringLiteral("%22");
        else
            url += ch;
    }
    return url;
}

// One `![[name]]` match as a markdown image; unresolvable or non-picture
// embeds stay as the embed text they were.
QString embedImage(const QString &name, const QString &root, const QString &doc, const QString &dir)
{
    const QString target = wikiTarget(QStringLiteral("[[%1]]").arg(name), 2);
    const QString resolved = wikiResolve(root, doc, target);
    if (resolved.isEmpty() || !drawnImage(resolved))
        return QStringLiteral("![[%1]]").arg(name);
    return QStringLiteral("![%1](%2)").arg(name, embedSrc(resolved, root, dir));
}

QString embedLine(const QString &line, const QString &root, const QString &doc, const QString &dir)
{
    static const QRegularExpression embeds(QStringLiteral("!\\[\\[([^\\[\\]]+)\\]\\]"));
    QString out;
    qsizetype from = 0;
    for (auto it = embeds.globalMatch(line); it.hasNext();) {
        const QRegularExpressionMatch match = it.next();
        out += line.mid(from, match.capturedStart() - from);
        out += embedImage(match.captured(1), root, doc, dir);
        from = match.capturedEnd();
    }
    return out.isEmpty() ? line : out + line.mid(from);
}

} // namespace

void inlineEmbeds(MdSide *side, const QString &root, const QString &doc, const QString &dir)
{
    if (side->man || !side->text.contains(QLatin1String("[[")))
        return;
    QStringList redrawn;
    bool changed = false;
    const QStringList lines = side->text.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const QString out = embedLine(line, root, doc, dir);
        changed = changed || out != line;
        redrawn.append(out);
    }
    if (changed)
        side->text = redrawn.join(QLatin1Char('\n'));
}

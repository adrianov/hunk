// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

#include "RubyDetail.hpp"

#include <QFileInfo>

namespace {

QString afterInclude(const QString &line)
{
    QString text = line.trimmed();
    if (!text.startsWith(QLatin1Char('#')))
        return {};
    text = text.mid(1).trimmed();
    if (!text.startsWith(QLatin1String("include")))
        return {};
    if (text.size() > 7 && cppWord(text.at(7)))
        return {};
    return text.mid(7).trimmed();
}

} // namespace

QString cppIncPath(const QString &line)
{
    const QString text = afterInclude(line);
    if (text.size() < 3)
        return {};
    const QChar open = text.at(0);
    const QChar close = open == QLatin1Char('<') ? QLatin1Char('>')
                      : open == QLatin1Char('"') ? QLatin1Char('"')
                                                 : QChar();
    if (close.isNull())
        return {};
    const int end = text.indexOf(close, 1);
    return end < 2 ? QString() : text.mid(1, end - 1).trimmed();
}

LangDef cppIncAt(const QStringList &lines, const QString &path, const QString &name, int skip)
{
    for (int i = 0; i < lines.size(); ++i) {
        if (i + 1 == skip || QFileInfo(cppIncPath(lines.at(i))).completeBaseName() != name)
            continue;
        LangDef def;
        def.path = path;
        def.line = i + 1;
        def.signature = lines.at(i).trimmed();
        return def;
    }
    return {};
}

// A type the project does not define opens the #include that names it, in this file,
// the paired header or source, or a header this file includes.
LangDef cppInclude(const LangSpot &spot)
{
    if (spot.name.isEmpty() || spot.root.isEmpty() || spot.path.isEmpty())
        return {};
    const LangDef here = cppIncAt(linesFor(spot.root, spot.path), spot.path, spot.name, spot.line);
    if (here.found())
        return here;
    const QString pair = cppPairPath(spot.root, spot.path);
    if (!pair.isEmpty()) {
        const LangDef other = cppIncAt(linesFor(spot.root, pair), pair, spot.name, 0);
        if (other.found())
            return other;
    }
    return cppFollowInc(spot.root, spot.path, spot.name);
}

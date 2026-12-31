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

// The include path the hovered line names, when the word is that header's stem.
// This wins over same-named symbols and works for any case, `draw.hpp` as much
// as `LangLex.hpp`.
QString cppSelfInc(const LangSpot &spot)
{
    if (spot.line < 1 || spot.name.isEmpty() || spot.root.isEmpty() || spot.path.isEmpty())
        return {};
    const QStringList lines = linesFor(spot.root, spot.path);
    if (spot.line > lines.size())
        return {};
    const QString inc = cppIncPath(lines.at(spot.line - 1));
    return QFileInfo(inc).completeBaseName() == spot.name ? inc : QString();
}

bool cppIncSelf(const LangSpot &spot, LangDef *out)
{
    const QString inc = cppSelfInc(spot);
    const QString target = inc.isEmpty() ? QString() : cppHeadPath(spot.root, spot.path, inc);
    if (target.isEmpty())
        return false;
    const QStringList lines = linesFor(spot.root, target);
    if (lines.isEmpty())
        return false;
    out->path = target;
    out->line = 1;
    // Like a Ruby module, the header popup previews the whole module, not just
    // the include line that named it.
    out->whole = true;
    out->signature = lines.constFirst().trimmed();
    out->body = lines.join(QLatin1Char('\n'));
    return true;
}

// The include that names the type inside the paired header or source.
LangDef cppPairInc(const LangSpot &spot)
{
    const QString pair = cppPairPath(spot.root, spot.path);
    if (pair.isEmpty())
        return {};
    return cppIncAt(linesFor(spot.root, pair), pair, spot.name, 0);
}

// A type the project does not define opens the #include that names it, in this file,
// the paired header or source, or a header this file includes. The hovered include
// line itself is resolved earlier, in cppChoose, ahead of same-named symbols.
LangDef cppInclude(const LangSpot &spot)
{
    if (spot.name.isEmpty() || spot.root.isEmpty() || spot.path.isEmpty())
        return {};
    // The include-hop heuristic is a type search.
    if (!spot.name.at(0).isUpper())
        return {};
    const LangDef here = cppIncAt(linesFor(spot.root, spot.path), spot.path, spot.name, spot.line);
    if (here.found())
        return here;
    const LangDef other = cppPairInc(spot);
    return other.found() ? other : cppFollowInc(spot.root, spot.path, spot.name);
}

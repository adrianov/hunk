// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include "LangTune.hpp"

namespace {

bool colonAt(const QString &text, int at)
{
    return at >= 1 && text.at(at - 1) == QLatin1Char(':') && (at < 2 || text.at(at - 2) != QLatin1Char(':'));
}

int skipBack(const QString &text, int at)
{
    while (at > 0 && text.at(at - 1).isSpace())
        --at;
    return at;
}

QString callRecv(const QString &text, int open)
{
    int end = skipBack(text, open);
    int start = end;
    while (start > 0 && rubyWordChar(text.at(start - 1)))
        --start;
    const QString word = text.mid(start, end - start);
    if (word != QLatin1String("fetch") && word != QLatin1String("dig"))
        return {};
    return rubyReceiver(text, start);
}

bool constRecv(const QString &recv)
{
    const QString tail = recv.section(QLatin1String("::"), -1);
    return !tail.isEmpty() && tail.at(0).isUpper();
}

QString hashRecv(const QString &text, int at)
{
    if (!colonAt(text, at))
        return {};
    const int open = skipBack(text, at - 1) - 1;
    const QChar mark = open >= 0 ? text.at(open) : QChar();
    const QString recv = mark == QLatin1Char('[') ? rubyReceiver(text, open + 1)
        : mark == QLatin1Char('(') ? callRecv(text, open) : QString();
    return constRecv(recv) ? recv : QString();
}

QString hoverLine(const LangSpot &spot)
{
    const QStringList lines = linesFor(spot);
    if (spot.line < 1 || spot.line > lines.size() || spot.name.isEmpty())
        return {};
    return lines.at(spot.line - 1);
}

bool hashDef(const QString &root, const LangDef &def, const QString &name, bool old)
{
    return rubyHashOn(linesFor(root, def.path, old), def.line, name);
}

QList<LangDef> ownedKeys(const QList<LangDef> &hits, const LangSpot &spot, const QString &recv)
{
    QList<LangDef> owned;
    for (const LangDef &hit : hits) {
        if (hashDef(spot.root, hit, spot.name, spot.old) && rubyOwns(hit.owner, recv))
            owned.append(hit);
    }
    return owned;
}

} // namespace

bool rubyHashRead(const LangSpot &spot)
{
    const QString line = hoverLine(spot);
    if (line.isEmpty())
        return false;
    return !hashRecv(line, rubyNameAt(line, spot.column, spot.name)).isEmpty();
}

LangDef rubyHashPick(const QList<LangDef> &hits, const LangSpot &spot)
{
    if (!rubyHashRead(spot))
        return {};
    const QString line = hoverLine(spot);
    const QString recv = hashRecv(line, rubyNameAt(line, spot.column, spot.name));
    return langPick(ownedKeys(hits, spot, recv), spot.path);
}

bool rubyHashMine(const LangSpot &spot, const LangDef &def)
{
    return hashDef(spot.root, def, spot.name, spot.old);
}

bool rubyHashReadAt(const QString &line, int at)
{
    return !hashRecv(line, at).isEmpty();
}

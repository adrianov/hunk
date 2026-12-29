// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

// RSpec described_class opens the class from the enclosing describe.

#include "LangTune.hpp"
#include "RubyDetail.hpp"

namespace {

bool describeWord(const QString &word)
{
    return word == QLatin1String("describe") || word == QLatin1String("context");
}

bool describeType(const QString &line, QString *klass)
{
    QString word;
    int next = 0;
    if (!rubyHead(line, &word, &next) || next <= 0 || !describeWord(word))
        return false;
    next = rubySkip(line, next);
    if (next < line.size() && line.at(next) == QLatin1Char('('))
        next = rubySkip(line, next + 1);
    *klass = rubyConst(line, next, rubyWordEnd(line, next));
    return !klass->isEmpty();
}

QString describeClass(const QStringList &lines, int line)
{
    if (line < 1 || line > lines.size())
        return {};
    int limit = rubyIndent(lines.at(line - 1));
    for (int at = line; at >= 1; --at) {
        const QString &text = lines.at(at - 1);
        if (text.isEmpty())
            continue;
        const int indent = rubyIndent(text);
        if (indent > limit)
            continue;
        limit = indent;
        QString klass;
        if (describeType(text, &klass))
            return klass;
    }
    return {};
}

bool describedName(const QString &name)
{
    return name == QLatin1String("described_class")
        || name.startsWith(QLatin1String("described_class::"));
}

QString swapDescribed(const QString &name, const QString &klass)
{
    if (name == QLatin1String("described_class"))
        return klass;
    return klass + name.mid(QLatin1String("described_class").size());
}

bool fillDescribed(LangSpot *spot)
{
    const bool nameHit = describedName(spot->name);
    const bool recvHit = spot->receiver == QLatin1String("described_class");
    if (!nameHit && !recvHit)
        return false;
    const QString klass = describeClass(rubyFileLines(spot->root, spot->path, spot->line, spot->old), spot->line);
    if (klass.isEmpty())
        return false;
    if (nameHit)
        spot->name = swapDescribed(spot->name, klass);
    if (recvHit)
        spot->receiver = klass;
    return true;
}

} // namespace

QString rubyDescribeSeek(const QString &root, const QString &path, int line, const QString &name, bool old)
{
    if (!describedName(name))
        return {};
    LangSpot spot = defSpot(root, path, line, 0, name, {}, false, old);
    return fillDescribed(&spot) ? spot.name : QString();
}

bool rubyDescribeExtra(const LangSpot &spot, LangDef *out)
{
    LangSpot next = spot;
    if (!fillDescribed(&next))
        return false;
    *out = lookupDef(next);
    return true;
}

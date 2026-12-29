// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include "LangTune.hpp"

namespace {

int callDot(const QString &text, int column)
{
    int at = qMax(0, qMin(column, int(text.size())));
    while (at > 0 && rubyWordChar(text.at(at - 1)))
        --at;
    return at > 0 && text.at(at - 1) == QLatin1Char('.') ? at - 1 : -1;
}

int recvEnd(const QString &text, int dot)
{
    return dot > 0 && text.at(dot - 1) == QLatin1Char('&') ? dot - 1 : dot;
}

int builtScore(const QString &owner, const QString &type)
{
    if (owner == type || owner.endsWith(QStringLiteral("::") + type))
        return 2;
    return type.endsWith(QStringLiteral("::") + owner) ? 1 : 0;
}

} // namespace

QString rubyNewRecv(const QString &root, const QString &path, int line, int column, const QString &text, bool old)
{
    const QStringList lines = linesFor(defSpot(root, path, line, column, {}, {}, false, old));
    if (line < 1 || line > lines.size() || lines.at(line - 1) != text)
        return {};
    const int dot = callDot(text, column);
    if (dot < 0)
        return {};
    return rubyNewAt(lines, line, text, recvEnd(text, dot));
}

LangDef rubyBuiltCall(const QList<LangDef> &hits, const LangSpot &spot)
{
    const QString type = spot.receiver.left(spot.receiver.size() - 4);
    QList<LangDef> owned;
    int best = 0;
    for (const LangDef &def : hits) {
        const int score = def.signature.contains(QLatin1String("def self.")) ? 0 : builtScore(def.owner, type);
        if (score < best || score == 0)
            continue;
        if (score > best) {
            owned.clear();
            best = score;
        }
        owned.append(def);
    }
    return langPick(owned, spot.path);
}

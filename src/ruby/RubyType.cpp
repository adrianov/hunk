// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include "LangTune.hpp"

#include <algorithm>

// A scope such as active, or a query such as where, returns the model of the call before it.
bool rubyKeeps(const QString &root, const QString &word)
{
    static const QStringList queries = {
        "all", "where", "not", "or", "order", "reorder", "joins", "left_joins", "includes", "preload", "eager_load",
        "references", "merge", "select", "distinct", "group", "having", "limit", "offset", "lock", "readonly",
        "unscoped", "none",
    };
    if (queries.contains(word))
        return true;
    langEnsure(root, word);
    const QList<LangDef> hits = langHits(root, word, Lang::Ruby);
    return std::any_of(hits.cbegin(), hits.cend(),
                       [](const LangDef &def) { return def.signature.trimmed().startsWith(QLatin1String("scope ")); });
}

namespace {

int skipOp(const QString &line, int at)
{
    while (at < line.size() && QStringLiteral("+-*/%&|^").contains(line.at(at)))
        ++at;
    if (at + 1 < line.size() && QStringLiteral("=>~").contains(line.at(at + 1)))
        return -1;
    return at;
}

int rhsFrom(const QString &line, int end)
{
    const int at = skipOp(line, rubySkip(line, end));
    if (at < 0 || at >= line.size() || line.at(at) != QLatin1Char('='))
        return -1;
    return at + 1;
}

QString assignExpr(const QString &line, const QString &name)
{
    const int at = line.indexOf(name);
    if (at < 0 || !rubyWordHit(line, at, name))
        return {};
    const int rhs = rhsFrom(line, at + name.size());
    return rhs < 0 ? QString() : line.mid(rhs).trimmed();
}

QString lastExpr(const QStringList &lines, int from, int to, const QString &name)
{
    QString expr;
    for (int at = from; at <= to; ++at) {
        const QString rhs = assignExpr(lines.at(at - 1), name);
        if (!rhs.isEmpty())
            expr = rhs;
    }
    return expr;
}

QString constCall(const QString &expr)
{
    const int at = rubySkip(expr, 0);
    const QString type = rubyConst(expr, at, rubyWordEnd(expr, at));
    const int dot = at + type.size();
    if (type.isEmpty() || dot >= expr.size() || expr.at(dot) != '.')
        return {};
    return finderWord(wordAt(expr, rubySkip(expr, dot + 1))) ? type : QString();
}

// Words called after each dot outside brackets: exchanger_triggers and active in user.exchanger_triggers.active.
QStringList chainCalls(const QString &expr)
{
    QStringList calls;
    int depth = 0;
    for (int at = 0; at < expr.size(); ++at) {
        const QChar ch = expr.at(at);
        if (QStringLiteral("([{").contains(ch))
            ++depth;
        else if (QStringLiteral(")]}").contains(ch))
            --depth;
        else if (ch == QLatin1Char('.') && depth == 0)
            calls.append(wordAt(expr, at + 1));
    }
    return calls;
}

QString chainType(const QString &root, const QStringList &calls)
{
    for (auto call = calls.crbegin(); call != calls.crend(); ++call) {
        if (call->isEmpty() || call->at(0).isUpper())
            return {};
        const QString type = methodType(root, *call);
        if (!type.isEmpty() || !rubyKeeps(root, *call))
            return type;
    }
    return {};
}

QString exprType(const QString &root, const QString &expr)
{
    const int at = rubySkip(expr, 0);
    if (at < expr.size() && expr.at(at).isUpper())
        return constCall(expr);
    return chainType(root, chainCalls(expr));
}

} // namespace

// Relation chain. The text may include a leading assignment.
QString rubyOwnedExpr(const LangSpot &spot, const QString &expr)
{
    return exprType(spot.root, expr);
}

// Class a local in this method was assigned from, when that assignment returns one.
QString rubyLocalType(const LangSpot &spot, const RubyBound &bound)
{
    if (bound.opened <= 0)
        return {};
    const QString expr = lastExpr(bound.lines, bound.opened, spot.line, spot.receiver);
    return expr.isEmpty() ? QString() : exprType(spot.root, expr);
}

// Class a plain receiver name stands for: that assignment, or the method it follows.
QString rubyNameType(const LangSpot &spot, const QString &name)
{
    if (!plainName(name))
        return {};
    LangSpot local = spot;
    local.receiver = name;
    const RubyBound bound = rubyBound(local);
    const QString held = rubyLocalType(local, bound);
    return held.isEmpty() ? rubyFollow(local, bound) : held;
}

// A local assigned from a method opens that method on the class it returns.
// map(&:name) on a relation opens that method on the model.
QString rubyTyped(const LangSpot &spot, const QString &line)
{
    const QString lead = rubyLead(spot, line);
    if (!lead.isEmpty())
        return lead;
    const QString proc = rubyProcType(spot, line);
    if (!proc.isEmpty())
        return proc;
    const QString host = rubyEnumHost(spot, line);
    if (!host.isEmpty())
        return host;
    return rubyNameType(spot, spot.receiver);
}

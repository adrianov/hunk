// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"
#include "RubyDef.hpp"
#include "RubyDetail.hpp"
#include "SyntaxRule.hpp"

namespace {

bool hashKey(const QString &text, int end)
{
    if (end >= text.size() || text.at(end) != QLatin1Char(':'))
        return false;
    return end + 1 >= text.size() || text.at(end + 1) != QLatin1Char(':');
}

// Ruby's `name:` shorthand reads name; an ordinary `name: value` label does not.
bool shortKey(const QString &text, int end)
{
    const int value = rubySkip(text, end + 1);
    if (value >= text.size())
        return true;
    const QChar next = text.at(value);
    return next == QLatin1Char(',') || next == QLatin1Char(')') || next == QLatin1Char('}')
        || next == QLatin1Char(']') || next == QLatin1Char('#');
}

QString typeAt(const QString &text, int start, int end)
{
    QString constant = rubyConst(text, start, end);
    while (constant.startsWith(QLatin1String("::")))
        constant.remove(0, 2);
    if (!constant.isEmpty() || start >= end || text.at(start) != QLatin1Char(':'))
        return constant;
    return text.mid(start + 1, end - start - 1);
}

QString rubySpan(const QString &text, int start, int end, SynKind kind)
{
    if (hashKey(text, end) && !shortKey(text, end))
        return {};
    if (kind == SynKind::Keyword)
        return text.mid(start, end - start) == QLatin1String("super") ? QStringLiteral("super") : QString();
    if (kind == SynKind::Type)
        return typeAt(text, start, end);
    return text.mid(start, end - start);
}

void rubyReset(int ticket)
{
    schemaBump(ticket);
    rubyResetMix();
    rubyForgetLines();
}

} // namespace

const LangTune *rubyLayer()
{
    static const LangTune tune = {
        .lang = Lang::Ruby,
        .method = true,
        .variable = true,
        .type = true,
        .keyword = true,
        .name = rubySpan,
        .seek = rubyGrapeSeek,
        .extra = rubyGrapeExtra,
        .choose = rubyGroupChoose,
        .note = rubyGroupNote,
        .use = rubyUses,
        .reset = rubyReset,
        .open = rubyForward,
    };
    return &tune;
}

// ERB and Slim hover the same Ruby names without indexing those templates as definitions.
const LangTune *tmplLayer()
{
    static const LangTune tune = {
        .lang = Lang::Ruby,
        .method = true,
        .variable = true,
        .type = true,
        .keyword = true,
        .name = rubySpan,
        .seek = rubyGrapeSeek,
        .extra = rubyGrapeExtra,
        .choose = rubyGroupChoose,
        .note = nullptr,
        .use = nullptr,
        .reset = nullptr,
        .open = rubyForward,
    };
    return &tune;
}

namespace {

bool viewPath(const QString &path)
{
    const Lang lang = langFor(path);
    if (lang == Lang::Erb || lang == Lang::Slim)
        return true;
    return path.contains(QLatin1String("/views/"));
}

bool helperPath(const QString &path)
{
    return path.contains(QLatin1String("/helpers/")) || path.endsWith(QLatin1String("_helper.rb"));
}

QList<LangDef> helperHits(const QList<LangDef> &hits)
{
    QList<LangDef> helpers;
    for (const LangDef &def : hits) {
        if (helperPath(def.path))
            helpers.append(def);
    }
    return helpers;
}

} // namespace

// From a view or template, prefer app/helpers when several files define the same bare name.
LangDef rubyViewPick(const QList<LangDef> &hits, const QString &path)
{
    if (viewPath(path)) {
        const QList<LangDef> helpers = helperHits(hits);
        if (!helpers.isEmpty())
            return langPick(helpers, path);
    }
    return langPick(hits, path);
}

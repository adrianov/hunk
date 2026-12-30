// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

bool listed(const char *const *words, QStringView word, bool fold)
{
    if (!words)
        return false;
    const QString folded = fold ? word.toString().toLower() : QString();
    for (; *words; ++words) {
        if (fold ? folded == QLatin1String(*words) : word == QLatin1String(*words))
            return true;
    }
    return false;
}

const char *kDefs[] = {"def ", "defp ", "fn ", "fun ", "func ", "function ", "sub ", nullptr};

bool afterDef(const QString &text, int start)
{
    const QStringView head = QStringView(text).left(start);
    for (const char *const *word = kDefs; *word; ++word) {
        const QLatin1String key(*word);
        if (!head.endsWith(key))
            continue;
        const int at = int(head.size() - key.size());
        if (at == 0)
            return true;
        const QChar prev = head.at(at - 1);
        if (!prev.isLetterOrNumber() && prev != QLatin1Char('_'))
            return true;
    }
    return false;
}

bool leadCall(const QString &text, int start)
{
    return afterDef(text, start) || (start > 0 && text.at(start - 1) == '.');
}

bool methodAt(const QString &text, int start, int end)
{
    if (start > 1 && text.at(start - 1) == ':' && text.at(start - 2) == ':')
        return true;
    return end < text.size() && text.at(end) == '(';
}

// Markup and data languages keep their names plain; only their listed words color.
bool plainWords(const Rule &rule)
{
    return (rule.flags & (Html | Md | Cmake | Gherkin | Toml | Man | Pbx | Strings)) != 0;
}

// A name after def, a dot, or before "(" is a method. Other names are variables.
SynKind identKind(const QString &text, int start, int end, const Rule &rule)
{
    const QStringView word = QStringView(text).sliced(start, end - start);
    if (listed(rule.words, word, (rule.flags & Fold) != 0))
        return SynKind::Keyword;
    if (plainWords(rule))
        return SynKind::Plain;
    if (leadCall(text, start))
        return SynKind::Method;
    if ((rule.flags & Caps) != 0 && word.at(0).isUpper())
        return SynKind::Type;
    if (methodAt(text, start, end))
        return SynKind::Method;
    return SynKind::Variable;
}

} // namespace

bool wordChar(QChar ch, const Rule &rule)
{
    if (ch.isLetterOrNumber() || ch == QLatin1Char('_'))
        return true;
    return (rule.flags & RubyId) != 0 && (ch == QLatin1Char('?') || ch == QLatin1Char('!'));
}

int eatWord(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if (!text.at(index).isLetter() && text.at(index) != QLatin1Char('_'))
        return index;
    int cursor = index + 1;
    while (cursor < text.size() && wordChar(text.at(cursor), rule))
        ++cursor;
    const SynKind kind = identKind(text, index, cursor, rule);
    if (kind != SynKind::Plain)
        addSpan(out, index, cursor, kind);
    return cursor;
}

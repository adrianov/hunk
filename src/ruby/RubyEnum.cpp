// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

struct State {
    QString name;
    int line = 0;
    QString text;
};

bool enumLine(const QString &text)
{
    QString word;
    int next = 0;
    return rubyWord(text, rubySkip(text, 0), &word, &next) && word == QLatin1String("enum");
}

bool keyColon(const QString &text, int at)
{
    const int colon = rubySkip(text, at);
    if (colon >= text.size() || text.at(colon) != QLatin1Char(':'))
        return false;
    return colon + 1 >= text.size() || text.at(colon + 1) != QLatin1Char(':');
}

int takeWord(const QString &text, int at, int depth, int line, QList<State> *states)
{
    QString word;
    int next = 0;
    if (!rubyWord(text, at, &word, &next))
        return 0;
    if (depth > 0 && keyColon(text, next))
        states->append(State{word, line, text});
    return next;
}

void takeBrace(QChar ch, int *depth)
{
    if (ch == QLatin1Char('{'))
        ++*depth;
    else if (ch == QLatin1Char('}') && *depth > 0)
        --*depth;
}

void takeLine(const QString &text, int line, int *depth, QList<State> *states)
{
    for (int at = 0; at < text.size() && text.at(at) != QLatin1Char('#');) {
        const int next = takeWord(text, at, *depth, line, states);
        if (next > 0) {
            at = next;
            continue;
        }
        takeBrace(text.at(at), depth);
        ++at;
    }
}

void addState(QHash<QString, QList<LangDef>> *out, const QString &path, const QString &owner, const State &state)
{
    LangDef def;
    def.path = path;
    def.line = state.line;
    def.owner = owner;
    def.signature = state.text.trimmed();
    (*out)[state.name].append(def);
}

bool canNote(const QStringList &lines, int line, const QString &owner)
{
    return !owner.isEmpty() && line >= 1 && line <= lines.size() && enumLine(lines.at(line - 1));
}

} // namespace

// enum :status, { finished: 3 } indexes each value on that class.
void noteRubyEnum(const QStringList &lines, int line, const QString &path, const QString &owner,
                  QHash<QString, QList<LangDef>> *out)
{
    if (!canNote(lines, line, owner))
        return;
    int depth = 0;
    QList<State> states;
    for (int at = line; at <= rubySigEnd(lines, line); ++at)
        takeLine(lines.at(at - 1), at, &depth, &states);
    for (const State &state : states)
        addState(out, path, owner, state);
}

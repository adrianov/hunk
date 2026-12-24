// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include <QRegularExpression>

namespace {

QString rubySingular(const QString &name)
{
    static const char *ends[][2] = {{"people", "person"}, {"children", "child"}, {"men", "man"}, {"ies", "y"},
                                    {"sses", "ss"}, {"ches", "ch"}, {"shes", "sh"}, {"xes", "x"}};
    for (const auto &end : ends) {
        if (name.endsWith(QLatin1String(end[0])))
            return name.chopped(qstrlen(end[0])) + QLatin1String(end[1]);
    }
    return name.endsWith(QLatin1Char('s')) ? name.chopped(1) : name;
}

QStringList percentWords(const QString &text)
{
    static const QRegularExpression list(QStringLiteral("%[wi][\\[(<{]([^\\])>}]+)[\\])>}]"));
    const QRegularExpressionMatch match = list.match(text);
    return match.hasMatch() ? match.captured(1).split(QLatin1Char(' '), Qt::SkipEmptyParts) : QStringList();
}

QStringList quotedWords(const QString &text)
{
    static const QRegularExpression word(QStringLiteral("['\"]([A-Za-z_]\\w*)['\"]"));
    QStringList words;
    QRegularExpressionMatchIterator it = word.globalMatch(text);
    while (it.hasNext())
        words.append(it.next().captured(1));
    return words;
}

QStringList listWords(const QString &text)
{
    const QStringList marked = percentWords(text);
    return marked.isEmpty() ? quotedWords(text) : marked;
}

bool assignAfter(const QString &line, int at)
{
    const int eq = rubySkip(line, at);
    if (eq >= line.size() || line.at(eq) != QLatin1Char('='))
        return false;
    return eq + 1 >= line.size() || !QStringLiteral("=>~").contains(line.at(eq + 1));
}

bool constLine(const QString &line, const QString &name)
{
    int from = 0;
    while (from < line.size()) {
        const int at = line.indexOf(name, from);
        if (at < 0)
            return false;
        if (rubyWordHit(line, at, name) && assignAfter(line, at + name.size()))
            return true;
        from = at + 1;
    }
    return false;
}

QStringList constWords(const QStringList &lines, const QString &name)
{
    for (const QString &line : lines) {
        if (!constLine(line, name))
            continue;
        const QStringList words = listWords(line.mid(line.indexOf(QLatin1Char('=')) + 1));
        if (!words.isEmpty())
            return words;
    }
    return {};
}

bool eachMatch(const QString &text, QString *recv, QString *var)
{
    static const QRegularExpression each(QStringLiteral("(\\S+)\\.each\\b.*\\|\\s*(\\w+)"));
    const QRegularExpressionMatch match = each.match(text);
    if (!match.hasMatch())
        return false;
    *recv = match.captured(1);
    *var = match.captured(2);
    return true;
}

QStringList wordsFrom(const QStringList &lines, const QString &recv)
{
    const QStringList words = listWords(recv);
    if (!words.isEmpty() || recv.isEmpty() || !recv.at(0).isUpper())
        return words;
    return constWords(lines, recv);
}

} // namespace

QString rubyInflect(const QString &word, const QString &how)
{
    if (how == QLatin1String("singularize"))
        return rubySingular(word);
    if (how == QLatin1String("pluralize"))
        return rubyPlural(word);
    return how.isEmpty() ? word : QString();
}

QStringList rubyEachWords(const QStringList &lines, int line, QString *var)
{
    const int indent = rubyIndent(lines.at(line - 1));
    for (int at = line - 1; at >= 1; --at) {
        const QString text = lines.at(at - 1);
        if (text.trimmed().isEmpty() || rubyIndent(text) >= indent)
            continue;
        QString recv;
        if (rubyEndLine(text) || !eachMatch(text, &recv, var))
            return {};
        return wordsFrom(lines, recv);
    }
    return {};
}

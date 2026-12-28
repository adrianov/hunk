// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include <QRegularExpression>

namespace {

void addName(QStringList *names, const QString &name)
{
    if (!name.isEmpty() && name.at(0).isLower() && !names->contains(name))
        names->append(name);
}

QStringList expandNames(const QStringList &words, const QString &prefix, const QString &how, const QString &suffix)
{
    QStringList names;
    for (const QString &word : words)
        addName(&names, prefix + rubyInflect(word, how) + suffix);
    return names;
}

QStringList interpNames(const QStringList &lines, int line, const QString &text)
{
    static const QRegularExpression interp(QStringLiteral("^([^#]*)#\\{(\\w+)(?:\\.(\\w+))?\\}(.*)$"));
    const QRegularExpressionMatch match = interp.match(text);
    QString var;
    if (!match.hasMatch())
        return {};
    const QStringList words = rubyEachWords(lines, line, &var);
    if (words.isEmpty() || match.captured(2) != var)
        return {};
    return expandNames(words, match.captured(1), match.captured(3), match.captured(4));
}

QStringList quotedNames(const QStringList &lines, int line, const QString &quote, const QString &quoted)
{
    if (quote == QLatin1String("\"") && quoted.contains(QLatin1String("#{")))
        return interpNames(lines, line, quoted);
    return quoted.isEmpty() ? QStringList() : QStringList{quoted};
}

QStringList bareNames(const QStringList &lines, int line, const QString &word)
{
    QString var;
    const QStringList words = rubyEachWords(lines, line, &var);
    return word == var ? words : QStringList();
}

bool defineHead(const QString &line, int *at)
{
    QString word;
    int next = 0;
    if (!rubyWord(line, rubySkip(line, 0), &word, &next) || word != QLatin1String("define_method"))
        return false;
    *at = rubySkip(line, next);
    if (*at < line.size() && line.at(*at) == QLatin1Char('('))
        *at = rubySkip(line, *at + 1);
    return *at < line.size();
}

bool quotedAt(const QString &line, int at, QString *quote, QString *quoted)
{
    if (at >= line.size() || (line.at(at) != QLatin1Char('"') && line.at(at) != QLatin1Char('\'')))
        return false;
    const int end = line.indexOf(line.at(at), at + 1);
    if (end <= at)
        return false;
    *quote = line.mid(at, 1);
    *quoted = line.mid(at + 1, end - at - 1);
    return true;
}

QStringList defineNames(const QStringList &lines, int line)
{
    const QString text = lines.at(line - 1);
    int at = 0;
    if (!defineHead(text, &at))
        return {};
    const bool symbol = text.at(at) == QLatin1Char(':');
    if (symbol)
        at = rubySkip(text, at + 1);
    QString quote;
    QString quoted;
    if (quotedAt(text, at, &quote, &quoted))
        return quotedNames(lines, line, quote, quoted);
    QString word;
    int next = 0;
    if (!rubyWord(text, at, &word, &next))
        return {};
    return symbol ? QStringList{word} : bareNames(lines, line, word);
}

} // namespace

// define_method :name, :name?, a quoted name, or a name built in an each over a word list.
bool rubyNoteDefine(const QStringList &lines, int line, const QString &path, const QString &owner,
                    QHash<QString, QList<LangDef>> *out)
{
    if (owner.isEmpty())
        return false;
    const QStringList names = defineNames(lines, line);
    if (names.isEmpty())
        return false;
    LangDef def = rubyAt(lines, line, path);
    def.owner = owner;
    for (const QString &name : names)
        (*out)[name].push_back(def);
    return true;
}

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

QStringList namedFrom(const QRegularExpressionMatch &match, const QStringList &lines, int line)
{
    if (!match.captured(1).isEmpty())
        return {match.captured(1)};
    if (!match.captured(2).isEmpty())
        return quotedNames(lines, line, match.captured(2), match.captured(3));
    return bareNames(lines, line, match.captured(4));
}

QStringList defineNames(const QStringList &lines, int line)
{
    static const QRegularExpression head(
        QStringLiteral("^\\s*define_method\\s*\\(?\\s*(?::(\\w+)|(['\"])(.*?)\\2|(\\w+))"));
    const QRegularExpressionMatch match = head.match(lines.at(line - 1));
    return match.hasMatch() ? namedFrom(match, lines, line) : QStringList();
}

} // namespace

// define_method :name, a quoted name, or a name built in an each over a word list.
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

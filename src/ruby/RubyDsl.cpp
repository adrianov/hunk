// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

#include <QRegularExpression>

namespace {

// Visibility and callbacks such as before_action :name point at a method; they do not declare one.
bool callWord(const QString &word)
{
    static const QRegularExpression words(QStringLiteral(
        "^(((skip|prepend|append)_)?(before|after|around)_\\w+|validate|helper_method|module_function"
        "|private|protected|public|(private|public)_(constant|class_method))$"));
    return words.match(word).hasMatch();
}

bool symbolArg(const QString &line, int at, QString *name)
{
    if (at + 1 >= line.size() || line.at(at) != QLatin1Char(':') || line.at(at + 1) == QLatin1Char(':'))
        return false;
    return rubyWord(line, at + 1, name, &at);
}

bool quoteArg(const QString &line, int at, QString *name)
{
    if (at >= line.size() || (line.at(at) != QLatin1Char('"') && line.at(at) != QLatin1Char('\'')))
        return false;
    const int end = line.indexOf(line.at(at), at + 1);
    if (end <= at + 1)
        return false;
    *name = line.mid(at + 1, end - at - 1);
    return true;
}

bool keywordArg(const QString &line, int at, QString *name)
{
    int next = 0;
    if (!rubyWord(line, at, name, &next) || name->at(0).isUpper())
        return false;
    next = rubySkip(line, next);
    return next < line.size() && line.at(next) == QLatin1Char(':')
        && (next + 1 >= line.size() || line.at(next + 1) != QLatin1Char(':'));
}

bool dslArg(const QString &line, int at, QString *name)
{
    at = rubySkip(line, at);
    if (at < line.size() && line.at(at) == QLatin1Char('('))
        at = rubySkip(line, at + 1);
    return symbolArg(line, at, name) || quoteArg(line, at, name) || keywordArg(line, at, name);
}

} // namespace

bool rubyDsl(const QString &line, QString *name)
{
    int next = 0;
    QString word;
    // Grape `use :group` copies a params group; it does not declare one. Rack `use Middleware` is not DSL.
    // `params :group` is a named group, not a has_many-style declaration.
    if (!rubyWord(line, rubySkip(line, 0), &word, &next) || callWord(word) || rubyUseWord(word)
        || rubyParamsWord(word) || rubyActionWord(word) || word == QLatin1String("define_method"))
        return false;
    return dslArg(line, next, name);
}

void rubyNoteBoolPred(const QString &name, const QString &text, QHash<QString, QList<LangDef>> *out)
{
    QString word;
    int next = 0;
    if (!rubyWord(text, rubySkip(text, 0), &word, &next))
        return;
    if (word != QLatin1String("field") && word != QLatin1String("attribute"))
        return;
    const QList<LangDef> &defs = (*out)[name];
    if (defs.isEmpty())
        return;
    const LangDef def = defs.last();
    if (def.signature.contains(QLatin1String(":boolean")) || def.signature.contains(QLatin1String("Boolean")))
        (*out)[name + QLatin1Char('?')].append(def);
}

bool rubyCallbackUse(const QString &line, const QString &name)
{
    if (name.isEmpty())
        return false;
    int at = rubySkip(line, 0);
    QString word;
    if (!rubyWord(line, at, &word, &at) || !callWord(word))
        return false;
    while (at < line.size()) {
        QString found;
        if (symbolArg(line, at, &found) && found == name)
            return true;
        ++at;
    }
    return false;
}

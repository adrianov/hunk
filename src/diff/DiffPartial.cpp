// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffPartial.hpp"

#include "SyntaxRule.hpp"

#include <QFileInfo>
#include <QRegularExpression>

namespace {

const QString kPartialName = QStringLiteral(R"(_?[\w-]+(?:/[\w-]+)*)");

bool viewDoc(const QString &doc)
{
    const Lang lang = langFor(doc);
    return lang == Lang::Erb || lang == Lang::Slim || doc.endsWith(QLatin1String(".jbuilder"));
}

QString quotedName(const QString &text, int column)
{
    static const QRegularExpression quoted(QStringLiteral("['\"](") + kPartialName + QStringLiteral(")['\"]"));
    for (auto it = quoted.globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch match = it.next();
        if (column >= match.capturedStart(1) && column < match.capturedEnd(1))
            return match.captured(1);
    }
    return {};
}

bool partialWord(const QString &word)
{
    static const QRegularExpression name(QLatin1Char('^') + kPartialName + QLatin1Char('$'));
    return name.match(word).hasMatch();
}

QString underscored(const QString &word)
{
    const int at = word.lastIndexOf(QLatin1Char('/')) + 1;
    if (at < word.size() && word.at(at) != QLatin1Char('_'))
        return word.left(at) + QLatin1Char('_') + word.mid(at);
    return word;
}

QString viewSuffix(const QString &path)
{
    const QString base = QFileInfo(path).fileName();
    const int dot = base.indexOf(QLatin1Char('.'));
    return dot < 0 ? QString() : base.mid(dot);
}

QString viewsRoot(const QString &doc)
{
    const int at = doc.lastIndexOf(QLatin1String("views/"));
    return at < 0 ? QStringLiteral("app/views/") : doc.left(at + 6);
}

} // namespace

QStringList railsPartials(const QString &doc, const QString &text, int column, const QString &pathWord)
{
    const QString word = pathWord.isEmpty() ? quotedName(text, column) : pathWord;
    if (!viewDoc(doc) || !partialWord(word))
        return {};
    const QString suffix = viewSuffix(doc);
    const QString file = underscored(word) + suffix;
    if (!word.contains(QLatin1Char('/')))
        return {file};
    return {QLatin1Char('/') + viewsRoot(doc) + file};
}

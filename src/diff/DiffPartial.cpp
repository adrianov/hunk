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
    if (lang == Lang::Erb || lang == Lang::Slim || doc.endsWith(QLatin1String(".jbuilder"))
        || doc.endsWith(QLatin1String(".arb")))
        return true;
    return doc.startsWith(QLatin1String("app/admin/")) && doc.endsWith(QLatin1String(".rb"));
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

QStringList viewSuffixes(const QString &path)
{
    const QString suffix = viewSuffix(path);
    if (suffix == QLatin1String(".rb"))
        return {QStringLiteral(".arb"), QStringLiteral(".html.arb"), QStringLiteral(".html.erb"),
                QStringLiteral(".html.slim"), QStringLiteral(".html.haml")};
    if (suffix == QLatin1String(".arb"))
        return {QStringLiteral(".arb"), QStringLiteral(".html.arb")};
    return suffix.isEmpty() ? QStringList{} : QStringList{suffix};
}

QString viewsRoot(const QString &doc)
{
    const int at = doc.lastIndexOf(QLatin1String("views/"));
    return at < 0 ? QStringLiteral("app/views/") : doc.left(at + 6);
}

QStringList partialPaths(const QString &doc, const QString &word)
{
    const bool local = !word.contains(QLatin1Char('/')) && !doc.endsWith(QLatin1String(".rb"));
    const QString stem = underscored(word);
    QStringList paths;
    for (const QString &suffix : viewSuffixes(doc)) {
        const QString file = stem + suffix;
        paths.append(local ? file : QLatin1Char('/') + viewsRoot(doc) + file);
    }
    return paths;
}

} // namespace

QStringList railsPartials(const QString &doc, const QString &text, int column, const QString &pathWord)
{
    const QString word = pathWord.isEmpty() ? quotedName(text, column) : pathWord;
    if (!viewDoc(doc) || !partialWord(word))
        return {};
    return partialPaths(doc, word);
}

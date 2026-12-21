// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCassette.hpp"

#include "SyntaxRule.hpp"

#include <QRegularExpression>

namespace {

const QString kCassetteName = QStringLiteral(R"([\w-]+(?:/[\w-]+)*)");

QString quotedName(const QString &text, int column)
{
    static const QRegularExpression quoted(QStringLiteral("['\"](") + kCassetteName
                                           + QStringLiteral(R"((?:\.(?:yml|yaml))?)['"])"));
    for (auto it = quoted.globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch match = it.next();
        if (column >= match.capturedStart(1) && column < match.capturedEnd(1))
            return match.captured(1);
    }
    return {};
}

QString cassetteStem(QString word)
{
    if (word.endsWith(QLatin1String(".yaml")))
        word.chop(5);
    else if (word.endsWith(QLatin1String(".yml")))
        word.chop(4);
    return word;
}

bool cassetteWord(const QString &word)
{
    static const QRegularExpression name(QLatin1Char('^') + kCassetteName + QStringLiteral(R"((?:\.(?:yml|yaml))?$)"));
    return name.match(word).hasMatch();
}

QStringList cassetteFiles(const QString &stem)
{
    static const char *dirs[] = {"spec/cassettes/", "spec/vcr_cassettes/", "fixtures/vcr_cassettes/",
                                 "test/cassettes/", "test/vcr_cassettes/", nullptr};
    QStringList targets;
    for (const char *const *dir = dirs; *dir; ++dir) {
        targets.append(QLatin1Char('/') + QLatin1String(*dir) + stem + QLatin1String(".yml"));
        targets.append(QLatin1Char('/') + QLatin1String(*dir) + stem + QLatin1String(".yaml"));
    }
    return targets;
}

} // namespace

QStringList vcrCassettes(const QString &doc, const QString &text, int column, const QString &pathWord)
{
    if (langFor(doc) != Lang::Ruby)
        return {};
    const QString word = pathWord.isEmpty() ? quotedName(text, column) : pathWord;
    if (!cassetteWord(word))
        return {};
    return cassetteFiles(cassetteStem(word));
}

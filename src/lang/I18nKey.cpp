// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "I18nKey.hpp"

#include "I18nYaml.hpp"

#include <QRegularExpression>
#include <QRegularExpressionMatch>

namespace {

// Skips blanks and one opening paren after a call name; returns the read position.
int pastCall(const QString &text, int at)
{
    while (at < text.size() && text.at(at).isSpace())
        ++at;
    if (at < text.size() && text.at(at) == QLatin1Char('(')) {
        ++at;
        while (at < text.size() && text.at(at).isSpace())
            ++at;
    }
    return at;
}

int wordEnd(const QString &text, int at)
{
    while (at < text.size() && (text.at(at).isLetterOrNumber() || text.at(at) == QLatin1Char('_')
                                || text.at(at) == QLatin1Char('.') || text.at(at) == QLatin1Char('-')))
        ++at;
    return at;
}

// The key when the call argument opens with a quote, when `pos` sits inside it.
QString quotedKey(const QString &text, int at, int pos)
{
    QString key;
    int end = 0;
    const bool quoted = quotedAt(text, at, &key, &end);
    return quoted && pos >= at && pos < end ? key : QString();
}

// The key one call site spans at `at`, when `pos` sits inside its first argument.
QString callKey(const QString &text, int at, bool symbol, int pos)
{
    if (at >= text.size())
        return {};
    if (text.at(at) == QLatin1Char('\'') || text.at(at) == QLatin1Char('"'))
        return quotedKey(text, at, pos);
    if (!symbol)
        return {};
    const int end = wordEnd(text, at);
    return end > at && pos >= at && pos <= end ? text.mid(at, end - at) : QString();
}

} // namespace

QString i18nKeyAt(const QString &text, int pos)
{
    static const QRegularExpression call(QStringLiteral("(?<![\\w])I18n\\.(?:t|translate)\\b"));
    auto it = call.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        int at = pastCall(text, match.capturedEnd());
        bool symbol = false;
        if (at < text.size() && text.at(at) == QLatin1Char(':')) {
            symbol = true;
            ++at;
        }
        const QString key = callKey(text, at, symbol, pos);
        if (!key.isEmpty())
            return key;
    }
    return {};
}

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "I18nYaml.hpp"

#include <QSet>

// The leading spaces of a line; YAML forbids tabs, so anything else counts as one.
int indentOf(const QString &line)
{
    int at = 0;
    while (at < line.size() && line.at(at) == QLatin1Char(' '))
        ++at;
    return at;
}

namespace {

// The closing index of a single-quoted literal, honoring '' pairs; -1 when unterminated.
int singleClose(const QString &text, int at)
{
    for (int i = at; i < text.size(); ++i) {
        if (text.at(i) != QLatin1Char('\''))
            continue;
        if (i + 1 < text.size() && text.at(i + 1) == QLatin1Char('\'')) {
            ++i;
            continue;
        }
        return i;
    }
    return -1;
}

// The closing index of a double-quoted literal, skipping backslash pairs; -1 when unterminated.
int doubleClose(const QString &text, int at)
{
    for (int i = at; i < text.size(); ++i) {
        if (text.at(i) == QLatin1Char('\\'))
            ++i;
        else if (text.at(i) == QLatin1Char('"'))
            return i;
    }
    return -1;
}

} // namespace

// A quoted literal from `at` (the quote). The key keeps its escape sequences;
// unescape() and the single-quote replace handle those.
bool quotedAt(const QString &text, int at, QString *key, int *end)
{
    if (at >= text.size())
        return false;
    const QChar quote = text.at(at);
    const bool single = quote == QLatin1Char('\'');
    if (!single && quote != QLatin1Char('"'))
        return false;
    const int close = single ? singleClose(text, at + 1) : doubleClose(text, at + 1);
    if (close < 0)
        return false;
    *key = text.mid(at + 1, close - at - 1);
    *end = close + 1;
    return true;
}

namespace {

// The character a backslash escape stands for; anything else stays as written.
QChar escapeChar(QChar next)
{
    if (next == QLatin1Char('n'))
        return QLatin1Char('\n');
    if (next == QLatin1Char('t'))
        return QLatin1Char('\t');
    return next;
}

QString unescape(const QString &body)
{
    QString out;
    for (int i = 0; i < body.size(); ++i) {
        if (body.at(i) != QLatin1Char('\\') || i + 1 >= body.size())
            out += body.at(i);
        else
            out += escapeChar(body.at(++i));
    }
    return out;
}

// The value of a quoted scalar: double quotes unescape, single quotes keep '' as '.
QString quotedPlain(const QString &value, bool doubleQuoted)
{
    QString key;
    int end = 0;
    if (!quotedAt(value, 0, &key, &end))
        return {};
    if (doubleQuoted)
        return unescape(key);
    return key.replace(QStringLiteral("''"), QStringLiteral("'"));
}

// The value of a plain scalar: a trailing ` # comment` drops.
QString barePlain(const QString &value)
{
    return value.left(value.indexOf(QStringLiteral(" #"))).trimmed();
}

} // namespace

// A scalar as YAML stores it: quoted forms unwrap, a plain form drops its comment.
QString plainValue(const QString &value)
{
    const bool single = value.startsWith(QLatin1Char('\''));
    const bool doubleQuoted = !single && value.startsWith(QLatin1Char('"'));
    if (!single && !doubleQuoted)
        return barePlain(value);
    return quotedPlain(value, doubleQuoted);
}

bool isBlockHeader(const QString &value)
{
    static const QSet<QString> headers {QStringLiteral("|"), QStringLiteral("|-"), QStringLiteral("|+"),
                                        QStringLiteral(">"), QStringLiteral(">-"), QStringLiteral(">+")};
    return headers.contains(value);
}

int blockLines(const QStringList &lines, int at, int indent, QStringList *parts)
{
    int taken = 0;
    for (int i = at; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const bool blank = line.trimmed().isEmpty();
        if (!blank && indentOf(line) <= indent)
            break;
        parts->append(blank ? QString() : line.trimmed());
        ++taken;
    }
    return taken;
}

// The body lines of a `|` or `>` block: everything more indented than its key.
QString blockBody(const QStringList &lines, int at, int indent, bool fold, int *consumed)
{
    QStringList parts;
    *consumed = blockLines(lines, at, indent, &parts);
    while (!parts.isEmpty() && parts.last().isEmpty())
        parts.removeLast();
    return fold ? parts.join(QLatin1Char(' ')) : parts.join(QLatin1Char('\n'));
}

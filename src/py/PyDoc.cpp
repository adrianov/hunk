// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

// The snippet a Python definition shows: the docstring below it, or the
// "#" comment lines above it, decorators skipped.

#include "PyNav.hpp"

namespace {

// The triple quote a trimmed line opens with, or empty.
QString docMark(const QString &trimmed)
{
    if (trimmed.startsWith(QLatin1String("\"\"\"")) || trimmed.startsWith(QLatin1String("'''")))
        return trimmed.left(3);
    return {};
}

// The docstring closed by the quotes at `end`, with its tail line added.
QStringList docTail(QStringList doc, const QString &body, int end)
{
    const QString tail = body.left(end).trimmed();
    if (!tail.isEmpty())
        doc.append(tail);
    return doc;
}

// The index of the line that opens the docstring after the def, or -1 when
// the next code line opens nothing.
int openAt(const QStringList &lines, int line)
{
    for (int at = line; at < lines.size(); ++at) {
        const QString trimmed = lines.at(at).trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#')))
            continue;
        return docMark(trimmed).isEmpty() ? -1 : at;
    }
    return -1;
}

// The first paragraph of a docstring whose opening line was before `from`.
QStringList pyDocBody(const QStringList &lines, int from, const QString &mark, const QString &first)
{
    QStringList doc;
    if (!first.isEmpty())
        doc.append(first);
    for (int at = from; at < lines.size(); ++at) {
        const QString body = lines.at(at).trimmed();
        const int end = body.indexOf(mark);
        if (end >= 0)
            return docTail(doc, body, end);
        if (body.isEmpty()) {
            if (!doc.isEmpty())
                break; // the first paragraph ends at a blank line
            continue;
        }
        doc.append(body);
    }
    return doc;
}

} // namespace

// The docstring below the def, when the next code line opens one.
QString pyDocstring(const QStringList &lines, int line)
{
    const int at = openAt(lines, line);
    if (at < 0)
        return {};
    const QString trimmed = lines.at(at).trimmed();
    const QString mark = docMark(trimmed);
    const QString rest = trimmed.mid(3);
    const int close = rest.indexOf(mark);
    if (close >= 0)
        return rest.left(close).trimmed();
    return pyDocBody(lines, at + 1, mark, rest.trimmed()).join(QLatin1Char(' '));
}

// The "#" comment lines above the def, decorators skipped.
QStringList pyNotes(const QStringList &lines, int line)
{
    QStringList notes;
    for (int at = line - 2; at >= 0; --at) {
        const QString trimmed = lines.at(at).trimmed();
        if (trimmed.startsWith(QLatin1Char('@')))
            continue; // a decorator may sit between the comment and the def
        if (!trimmed.startsWith(QLatin1Char('#')))
            break;
        notes.prepend(trimmed.mid(1).trimmed());
    }
    return notes;
}

// The docstring below `line`, or the # comments above `head`: a multi-line
// signature reads its docstring from the closing line but its fallback from
// the def line itself.
QString pyComment(const QStringList &lines, int line, int head)
{
    const QString doc = pyDocstring(lines, line);
    if (!doc.isEmpty())
        return doc;
    return pyNotes(lines, head).join(QLatin1Char(' '));
}

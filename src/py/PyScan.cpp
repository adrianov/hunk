// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

// One Python line with string literals blanked and the "#..." comment dropped,
// so declaration scanning and use finding never read inside strings.

#include "PyNav.hpp"

namespace {

// The index of the close of a single-quoted string that opens at `at`.
int stringEnd(const QString &raw, int at, QChar mark)
{
    for (int i = at + 1; i < raw.size(); ++i) {
        if (raw.at(i) == QLatin1Char('\\')) {
            ++i;
            continue;
        }
        if (raw.at(i) == mark)
            return i;
    }
    return raw.size();
}

void padTo(QString *out, int size)
{
    while (out->size() < size)
        out->append(QLatin1Char(' '));
}

// The index after a triple quote that closes on this line, or -1.
int closeTriple(const QString &raw, int at, QChar mark, QString *out)
{
    const int end = raw.indexOf(QString(3, mark), at);
    if (end < 0)
        return -1;
    padTo(out, end);
    out->append(QLatin1String("   "));
    return end + 3;
}

// The index after the quote at `at`: its own triple that stays open, or a
// single-quoted string blanked to its close or the end of the line.
int stringStop(const QString &raw, int at, QChar ch, PyText *text, QString *out)
{
    if (raw.mid(at, 3) == QString(3, ch)) {
        text->inside = true;
        text->mark = ch;
        padTo(out, at + 3);
        return at + 3;
    }
    const int end = stringEnd(raw, at, ch);
    padTo(out, end + 1);
    return end + 1;
}

} // namespace

bool pyWord(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_');
}

QString pyCode(const QString &raw, PyText *text)
{
    QString out;
    out.reserve(raw.size());
    int i = 0;
    while (i < raw.size()) {
        const QChar ch = raw.at(i);
        if (text->inside) {
            const int next = closeTriple(raw, i, text->mark, &out);
            if (next < 0)
                break;
            text->inside = false;
            i = next;
            continue;
        }
        if (ch == QLatin1Char('"') || ch == QLatin1Char('\'')) {
            i = stringStop(raw, i, ch, text, &out);
            continue;
        }
        if (ch == QLatin1Char('#'))
            break;
        out.append(ch);
        ++i;
    }
    return out;
}

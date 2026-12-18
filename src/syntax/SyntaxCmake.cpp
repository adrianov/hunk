// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

namespace {

// Index of the name inside ${name}, $ENV{name}, or $CACHE{name}, or -1.
int braceAt(const QString &text, int index)
{
    const QStringView rest = QStringView(text).sliced(index);
    if (rest.startsWith(QLatin1String("${")))
        return index + 2;
    if (rest.startsWith(QLatin1String("$ENV{"), Qt::CaseInsensitive))
        return index + 5;
    if (rest.startsWith(QLatin1String("$CACHE{"), Qt::CaseInsensitive))
        return index + 7;
    return -1;
}

} // namespace

// The whole ${name}, $ENV{name}, or $CACHE{name} reference is one variable.
int eatBrace(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if ((rule.flags & Cmake) == 0)
        return index;
    const int body = braceAt(text, index);
    if (body < 0)
        return index;
    const int end = text.indexOf(QLatin1Char('}'), body);
    if (end < 0)
        return index;
    addSpan(out, index, end + 1, SynKind::Variable);
    return end + 1;
}

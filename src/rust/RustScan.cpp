// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

namespace {

struct RustScan {
    int block = 0;
    int hashes = -1;
    QChar quote;
};

void blank(QString *out, int i)
{
    (*out)[i] = QLatin1Char(' ');
}

void takeRaw(QString *out, int *i, RustScan *scan)
{
    if (!rustRawEnd(*out, *i, scan->hashes)) {
        blank(out, *i);
        return;
    }
    blank(out, *i);
    for (int n = 1; n <= scan->hashes; ++n)
        blank(out, *i + n);
    *i += scan->hashes;
    scan->hashes = -1;
}

void takeQuote(QString *out, int *i, RustScan *scan)
{
    if (out->at(*i) == QLatin1Char('\\') && *i + 1 < out->size()) {
        blank(out, *i);
        blank(out, ++*i);
        return;
    }
    if (out->at(*i) == scan->quote)
        scan->quote = QChar();
    else
        blank(out, *i);
}

bool blockMark(QString *out, int *i, RustScan *scan, QChar left, QChar right, int delta)
{
    if (*i + 1 >= out->size() || out->at(*i) != left || out->at(*i + 1) != right)
        return false;
    scan->block += delta;
    blank(out, *i);
    blank(out, ++*i);
    return true;
}

void takeBlock(QString *out, int *i, RustScan *scan)
{
    if (blockMark(out, i, scan, QLatin1Char('/'), QLatin1Char('*'), 1))
        return;
    if (blockMark(out, i, scan, QLatin1Char('*'), QLatin1Char('/'), -1))
        return;
    blank(out, *i);
}

void takeLine(QString *out, int *i)
{
    for (; *i < out->size(); ++*i)
        blank(out, *i);
    --*i;
}

bool startRaw(QString *out, int *i, RustScan *scan)
{
    int hashes = 0;
    int quote = 0;
    if (!rustRawAt(*out, *i, &hashes, &quote))
        return false;
    scan->hashes = hashes;
    for (int at = *i; at <= quote; ++at)
        blank(out, at);
    *i = quote;
    return true;
}

bool startComment(QString *out, int *i, RustScan *scan)
{
    if (*i + 1 >= out->size() || out->at(*i) != QLatin1Char('/'))
        return false;
    if (out->at(*i + 1) == QLatin1Char('/')) {
        takeLine(out, i);
        return true;
    }
    if (out->at(*i + 1) != QLatin1Char('*'))
        return false;
    scan->block = 1;
    blank(out, *i);
    blank(out, ++*i);
    return true;
}

void startToken(QString *out, int *i, RustScan *scan)
{
    if (startComment(out, i, scan) || startRaw(out, i, scan))
        return;
    const QChar ch = out->at(*i);
    if (ch == QLatin1Char('"') || (ch == QLatin1Char('\'') && !rustLifetime(*out, *i)))
        scan->quote = ch;
}

QString codeLine(const QString &line, RustScan *scan)
{
    QString out = line;
    for (int i = 0; i < out.size(); ++i) {
        if (scan->block > 0)
            takeBlock(&out, &i, scan);
        else if (scan->hashes >= 0)
            takeRaw(&out, &i, scan);
        else if (!scan->quote.isNull())
            takeQuote(&out, &i, scan);
        else
            startToken(&out, &i, scan);
    }
    return out;
}

} // namespace

QStringList rustCodes(const QStringList &lines)
{
    QStringList codes;
    RustScan scan;
    for (const QString &line : lines)
        codes.append(codeLine(line, &scan));
    return codes;
}

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SyntaxRule.hpp"

#include "DiffDetail.hpp"

namespace {

int eatTpl(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    if (const int next = eatErb(text, index, rule, scan, out); next != index)
        return next;
    return eatSlim(text, index, rule, out);
}

// The per-language eaters: their flags decide which ones answer.
int eatFile(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if (const int next = eatLock(text, index, rule, out); next != index)
        return next;
    if (const int next = eatIgnore(text, index, rule, out); next != index)
        return next;
    if (const int next = eatOwners(text, index, rule, out); next != index)
        return next;
    return eatScm(text, index, rule, out);
}

// The data-format eaters: TOML, JSON, and Xcode project files.
int eatData(const QString &text, int index, const Rule &rule, QList<SynSpan> *out)
{
    if (const int next = eatToml(text, index, rule, out); next != index)
        return next;
    if (const int next = eatJson(text, index, rule, out); next != index)
        return next;
    return eatPbx(text, index, rule, out);
}

int eatLang(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    if (const int next = eatMan(text, index, rule, out); next != index)
        return next;
    if (const int next = eatDesktop(text, index, rule, out); next != index)
        return next;
    if (const int next = eatFile(text, index, rule, out); next != index)
        return next;
    if (const int next = eatData(text, index, rule, out); next != index)
        return next;
    if (const int next = eatTpl(text, index, rule, scan, out); next != index)
        return next;
    return index;
}

int nextMark(const QString &text, int index, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    if (const int next = eatMarkdown(text, index, rule, scan, out); next != index)
        return next;
    if (const int next = eatEnv(text, index, rule, out); next != index)
        return next;
    if (const int next = eatLang(text, index, rule, scan, out); next != index)
        return next;
    if (const int next = eatBrace(text, index, rule, out); next != index)
        return next;
    return takeToken(text, index, rule, scan, out);
}

int resumeLine(const QString &text, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    if (scan->embed != Lang::None)
        return resumeEmbed(text, rule, scan, out);
    if (scan->code)
        return resumeErb(text, rule, scan, out);
    if (scan->block)
        return resumeBlock(text, rule, scan, out);
    if (scan->triple && (scan->quote == '`' || scan->quote == '~'))
        return resumeFence(text, scan, out);
    if (scan->triple)
        return resumeString(text, scan, out);
    if (!scan->heredocs.isEmpty())
        return resumeHere(text, rule, scan, out);
    return 0;
}

void scanLine(const QString &text, const Rule &rule, Scan *scan, QList<SynSpan> *out)
{
    int index = resumeLine(text, rule, scan, out);
    while (index < text.size() && !scan->block && !scan->triple && !scan->code) {
        const int next = nextMark(text, index, rule, scan, out);
        index = next == index ? index + 1 : next;
    }
}

} // namespace

void colorSide(FileDiff *file, bool left, const Rule &rule)
{
    Scan scan;
    for (DiffRow &row : file->rows)
        scanLine(shownLine(left ? row.leftText : row.rightText), rule, &scan, left ? &row.leftSyn : &row.rightSyn);
}

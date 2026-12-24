// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffBlock.hpp"

#include "DiffHead.hpp"

namespace {

bool skipLine(const QList<DiffRow> &rows, int at)
{
    return blankLine(rows, at) || commentLine(rows, at);
}

// Walk one line above the change. Returns the header, -2 when the walk should stop, or -1 to keep going.
int headStep(const QList<DiffRow> &rows, int at, int *want, bool *same, int *inner)
{
    if (skipLine(rows, at))
        return -1;
    const int indent = lineIndent(rows, at);
    if (*same && indent > *want)
        return -1;
    if (*same && indent < *want)
        return -2;
    if (!*same && indent >= *want)
        return -1;
    if (!opensBlock(rows, at)) {
        *want = indent;
        *same = false;
        return -1;
    }
    if (*inner < 0)
        *inner = at;
    if (!controlHead(rows, at))
        return at;
    *want = indent;
    *same = false;
    return -1;
}

// Innermost enclosing opener. A control line such as `if` yields to the function around it.
int blockHead(const QList<DiffRow> &rows, int at)
{
    if (opensBlock(rows, at) && !controlHead(rows, at))
        return at;
    int inner = opensBlock(rows, at) ? at : -1;
    int want = lineIndent(rows, at);
    bool same = closerLine(rows, at);
    for (int i = at - 1; i >= 0; --i) {
        const int hit = headStep(rows, i, &want, &same, &inner);
        if (hit >= 0)
            return hit;
        if (hit == -2)
            return inner;
    }
    return inner;
}

int blockTail(const QList<DiffRow> &rows, int head)
{
    const int base = lineIndent(rows, head);
    for (int i = head + 1; i < rows.size(); ++i) {
        if (skipLine(rows, i))
            continue;
        if (lineIndent(rows, i) > base)
            continue;
        if (closerLine(rows, i))
            return i;
        return i - 1;
    }
    return rows.size() - 1;
}

int commentHead(const QList<DiffRow> &rows, int head)
{
    int from = head;
    int i = head - 1;
    while (i >= 0 && blankLine(rows, i))
        --i;
    for (; i >= 0 && commentLine(rows, i); --i)
        from = i;
    return from;
}

void pinRange(QSet<int> *shown, const QList<DiffRow> &rows, int from, int to)
{
    for (int row = from; row <= to; ++row) {
        if (rows.at(row).kind == RowKind::Context)
            shown->insert(row);
    }
}

} // namespace

void pinBlocks(QSet<int> *shown, const QList<DiffRow> &rows)
{
    for (int at = 0; at < rows.size(); ++at) {
        if (rows.at(at).kind == RowKind::Context)
            continue;
        const int head = blockHead(rows, at);
        if (head < 0)
            continue;
        pinRange(shown, rows, commentHead(rows, head), blockTail(rows, head));
    }
}

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffBlock.hpp"

#include "DiffFold.hpp"
#include "DiffHead.hpp"

namespace {

struct OpenBlock {
    int row = -1;
    int indent = 0;
    bool control = false;
    bool call = false;
};

bool namedHead(const QString &text)
{
    return text.startsWith(QLatin1String("def ")) || text.startsWith(QLatin1String("class "))
        || text.startsWith(QLatin1String("module "));
}

bool callHead(const QList<DiffRow> &rows, int at)
{
    const QString text = trimText(rows, at);
    if (namedHead(text) || text.endsWith(QLatin1Char('{')) || text.contains(QLatin1String(" do")))
        return false;
    return opensBlock(rows, at);
}

bool skipLine(const QList<DiffRow> &rows, int at)
{
    return blankLine(rows, at) || commentLine(rows, at);
}

int pickHead(const QList<OpenBlock> &stack)
{
    int call = -1;
    for (int i = stack.size() - 1; i >= 0; --i) {
        if (stack.at(i).control)
            continue;
        if (stack.at(i).call) {
            if (call < 0)
                call = stack.at(i).row;
            continue;
        }
        return stack.at(i).row;
    }
    if (call >= 0)
        return call;
    return stack.isEmpty() ? -1 : stack.last().row;
}

void popIndent(QList<OpenBlock> *stack, int indent)
{
    while (!stack->isEmpty() && stack->last().indent >= indent)
        stack->removeLast();
}

int closeHead(QList<OpenBlock> *stack, int indent)
{
    int closed = -1;
    bool control = false;
    while (!stack->isEmpty() && stack->last().indent >= indent) {
        closed = stack->last().row;
        control = stack->last().control;
        const int closedIndent = stack->last().indent;
        stack->removeLast();
        if (closedIndent <= indent)
            break;
    }
    if (closed >= 0 && !control)
        return closed;
    return pickHead(*stack);
}

QList<int> blockHeads(const QList<DiffRow> &rows)
{
    QList<int> heads(rows.size(), -1);
    QList<OpenBlock> stack;
    for (int at = 0; at < rows.size(); ++at) {
        if (skipLine(rows, at)) {
            heads[at] = pickHead(stack);
            continue;
        }
        const int indent = lineIndent(rows, at);
        if (closerLine(rows, at)) {
            heads[at] = closeHead(&stack, indent);
            continue;
        }
        popIndent(&stack, indent);
        if (opensBlock(rows, at))
            stack.append(OpenBlock{at, indent, controlHead(rows, at), callHead(rows, at)});
        heads[at] = pickHead(stack);
    }
    return heads;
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

QSet<int> changedHeads(const QList<DiffRow> &rows, const QList<int> &heads)
{
    QSet<int> used;
    for (int at = 0; at < rows.size(); ++at) {
        if (rows.at(at).kind != RowKind::Context && heads.at(at) >= 0)
            used.insert(heads.at(at));
    }
    return used;
}

int contextCount(const QList<DiffRow> &rows, int from, int to)
{
    int count = 0;
    for (int row = from; row <= to; ++row) {
        if (rows.at(row).kind == RowKind::Context)
            ++count;
    }
    return count;
}

bool keepBlock(const QList<DiffRow> &rows, int head, int from, int to)
{
    if (trimText(rows, head).startsWith(QLatin1String("def ")))
        return true;
    return contextCount(rows, from, to) <= kFoldWide;
}

} // namespace

void pinBlocks(QSet<int> *shown, const QList<DiffRow> &rows)
{
    const QList<int> heads = blockHeads(rows);
    for (int head : changedHeads(rows, heads)) {
        const int from = commentHead(rows, head);
        const int to = blockTail(rows, head);
        if (keepBlock(rows, head, from, to))
            pinRange(shown, rows, from, to);
    }
}

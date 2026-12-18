// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffRevert.hpp"

#include "DiffDetail.hpp"

namespace {

bool changed(const DiffRow &row)
{
    return row.kind != RowKind::Context;
}

int blockEdge(const QList<DiffRow> &rows, int row, int step)
{
    int at = row;
    while (at + step >= 0 && at + step < rows.size() && changed(rows.at(at + step)))
        at += step;
    return at;
}

bool blockAt(const QList<DiffRow> &rows, int row, int *first, int *last)
{
    if (row < 0 || row >= rows.size() || !changed(rows.at(row)))
        return false;
    *first = blockEdge(rows, row, -1);
    *last = blockEdge(rows, row, 1);
    return true;
}

int sideSize(const DiffRow &row, bool old)
{
    return (old ? row.leftText : row.rightText).size();
}

void addPick(QList<RevertPick> *picks, int row, bool entire, bool old, int start, int end)
{
    RevertPick pick;
    pick.row = row;
    pick.entire = entire;
    pick.old = old;
    pick.start = start;
    pick.end = end;
    picks->push_back(pick);
}

void addEdge(QList<RevertPick> *picks, const DiffRow &row, int index, bool old, int fromRow, int fromPos, int toRow,
             int toPos)
{
    const int size = sideSize(row, old);
    const int start = index == fromRow ? qBound(0, fromPos, size) : 0;
    const int end = index == toRow ? qBound(start, toPos, size) : size;
    if (start < end)
        addPick(picks, index, start == 0 && end == size, old, start, end);
}

void addSelected(QList<RevertPick> *picks, const QList<DiffRow> &rows, int index, bool old, int fromRow, int fromPos,
                 int toRow, int toPos)
{
    if (!changed(rows.at(index)))
        return;
    if (index > fromRow && index < toRow) {
        addPick(picks, index, true, old, 0, 0);
        return;
    }
    addEdge(picks, rows.at(index), index, old, fromRow, fromPos, toRow, toPos);
}

QList<RevertPick> selectionPicks(const QList<DiffRow> &rows, int fromRow, int fromPos, int toRow, int toPos, bool old)
{
    QList<RevertPick> picks;
    const int last = qMin(toRow, rows.size() - 1);
    for (int index = qMax(0, fromRow); index <= last; ++index)
        addSelected(&picks, rows, index, old, fromRow, fromPos, toRow, toPos);
    return picks;
}

QList<RevertPick> blockPicks(const QList<DiffRow> &rows, int first, int last)
{
    QList<RevertPick> picks;
    for (int index = first; index <= last; ++index) {
        if (changed(rows.at(index)))
            addPick(&picks, index, true, false, 0, 0);
    }
    return picks;
}

QString lineAt(const QStringList &lines, int number)
{
    if (number < 1 || number > lines.size())
        return {};
    return lines.at(number - 1);
}

int rawAt(const QString &raw, int viewAt)
{
    int column = 0;
    int index = 0;
    while (index < raw.size() && column < viewAt) {
        column += raw.at(index) == QLatin1Char('\t') ? 4 - (column % 4) : 1;
        ++index;
    }
    return index;
}

bool hitPart(const WordPart &part, bool old, int start, int end)
{
    const int at = old ? part.leftAt : part.rightAt;
    const int len = old ? part.leftLen : part.rightLen;
    if (len <= 0)
        return start < at && at < end;
    return at < end && start < at + len;
}

QString takePart(const QString &left, const QString &right, const WordPart &part, bool hit)
{
    if (hit)
        return left.mid(part.leftAt, part.leftLen);
    return right.mid(part.rightAt, part.rightLen);
}

QString spliceLine(const QString &left, const QString &right, bool old, int start, int end)
{
    QList<WordPart> parts;
    wordParts(left, right, &parts);
    QString out;
    for (const WordPart &part : parts)
        out += takePart(left, right, part, hitPart(part, old, start, end));
    return parts.isEmpty() ? right : out;
}

QString addedSlice(const QString &right, int start, int end)
{
    return right.left(start) + right.mid(end);
}

QString partialLine(const QString &left, const QString &right, bool old, int start, int end)
{
    const QString &side = old ? left : right;
    const int from = rawAt(side, start);
    const int to = rawAt(side, end);
    if (left.isEmpty())
        return old ? right : addedSlice(right, from, to);
    if (right.isEmpty())
        return old ? left.mid(from, qMax(0, to - from)) : QString();
    return spliceLine(left, right, old, from, to);
}

bool keepReverted(const DiffRow &row, const RevertPick &pick, const QString &left, const QString &right, QString *out)
{
    if (row.kind == RowKind::Add && pick.entire)
        return false;
    if (pick.entire) {
        *out = left;
        return true;
    }
    *out = partialLine(left, right, pick.old, pick.start, pick.end);
    return row.kind != RowKind::Add || !out->isEmpty();
}

const RevertPick *pickFor(const QList<RevertPick> &picks, int row)
{
    for (const RevertPick &pick : picks) {
        if (pick.row == row)
            return &pick;
    }
    return nullptr;
}

int keptEnd(const QList<int> &ends, int number)
{
    if (number < 1 || number > ends.size())
        return 1;
    return ends.at(number - 1);
}

void noteLine(QStringList *lines, QList<int> *ends, const QString &text, int end)
{
    lines->append(text);
    if (ends)
        ends->append(end);
}

} // namespace

QList<RevertPick> revertPicks(const QList<DiffRow> &rows, int row, bool selected, int fromRow, int fromPos, int toRow,
                              int toPos, bool old)
{
    int first = 0;
    int last = 0;
    if (!blockAt(rows, row, &first, &last))
        return {};
    if (selected) {
        const QList<RevertPick> picks = selectionPicks(rows, fromRow, fromPos, toRow, toPos, old);
        if (!picks.isEmpty())
            return picks;
    }
    return blockPicks(rows, first, last);
}

QStringList revertLines(const QStringList &left, const QStringList &right, const QList<DiffRow> &rows,
                        const QList<RevertPick> &picks, const QList<int> &leftEnds, const QList<int> &rightEnds,
                        QList<int> *ends)
{
    QStringList lines;
    for (int index = 0; index < rows.size(); ++index) {
        const DiffRow &row = rows.at(index);
        const RevertPick *pick = pickFor(picks, index);
        if (!pick) {
            if (row.rightNum > 0)
                noteLine(&lines, ends, lineAt(right, row.rightNum), keptEnd(rightEnds, row.rightNum));
            continue;
        }
        QString text;
        if (!keepReverted(row, *pick, lineAt(left, row.leftNum), lineAt(right, row.rightNum), &text))
            continue;
        const bool onRight = row.rightNum > 0;
        noteLine(&lines, ends, text, keptEnd(onRight ? rightEnds : leftEnds, onRight ? row.rightNum : row.leftNum));
    }
    return lines;
}

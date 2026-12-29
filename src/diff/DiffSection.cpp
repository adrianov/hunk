// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffSection.hpp"

#include "DiffHead.hpp"

namespace {

struct MdHead {
    int row = 0;
    int level = 0;
};

bool fenceLine(const QList<DiffRow> &rows, int at)
{
    const QString text = trimText(rows, at);
    return text.startsWith(QLatin1String("```")) || text.startsWith(QLatin1String("~~~"));
}

int headingLevel(const QList<DiffRow> &rows, int at)
{
    const QString text = trimText(rows, at);
    int level = 0;
    while (level < text.size() && text.at(level) == QLatin1Char('#') && level < 6)
        ++level;
    if (level == 0 || (level < text.size() && text.at(level) != QLatin1Char(' ')))
        return 0;
    return level;
}

void openHead(QList<MdHead> *open, int row, int level)
{
    while (!open->isEmpty() && open->last().level >= level)
        open->removeLast();
    open->append(MdHead{row, level});
}

int headTail(const QList<MdHead> &heads, int at, int last)
{
    for (int next = at + 1; next < heads.size(); ++next) {
        if (heads.at(next).level <= heads.at(at).level)
            return heads.at(next).row - 1;
    }
    return last;
}

void pinSection(QSet<int> *shown, const QList<DiffRow> &rows, int from, int to)
{
    for (int row = from; row <= to; ++row) {
        if (rows.at(row).kind == RowKind::Context)
            shown->insert(row);
    }
}

QList<MdHead> markdownHeads(const QList<DiffRow> &rows, QSet<int> *used)
{
    QList<MdHead> heads;
    QList<MdHead> open;
    bool fence = false;
    for (int at = 0; at < rows.size(); ++at) {
        if (fenceLine(rows, at))
            fence = !fence;
        else if (!fence) {
            const int level = headingLevel(rows, at);
            if (level > 0) {
                openHead(&open, at, level);
                heads.append(open.last());
            }
        }
        if (rows.at(at).kind != RowKind::Context && !open.isEmpty())
            used->insert(open.last().row);
    }
    return heads;
}

} // namespace

void pinMarkdown(QSet<int> *shown, const QList<DiffRow> &rows)
{
    QSet<int> used;
    const QList<MdHead> heads = markdownHeads(rows, &used);
    for (int at = 0; at < heads.size(); ++at) {
        const int from = heads.at(at).row;
        const int to = headTail(heads, at, rows.size() - 1);
        if (used.contains(from))
            pinSection(shown, rows, from, to);
    }
}

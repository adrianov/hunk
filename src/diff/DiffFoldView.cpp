// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffFold.hpp"
#include "ReviewNote.hpp"

namespace {

bool notedRow(const FileDiff &file, const DiffRow &row, const QSet<QString> &notes)
{
    return (row.leftNum > 0 && notes.contains(noteKey(file.path(), true, row.leftNum)))
        || (row.rightNum > 0 && notes.contains(noteKey(file.path(), false, row.rightNum)));
}

bool searchedRow(const DiffRow &row, const QString &query)
{
    if (query.isEmpty())
        return false;
    return (row.leftNum > 0 && row.leftText.contains(query, Qt::CaseInsensitive))
        || (row.rightNum > 0 && row.rightText.contains(query, Qt::CaseInsensitive));
}

void foldSpan(int local, int width, int *first, int *last)
{
    if (local < kFoldEdge)
        *last = qMin(*last, *first + kFoldStep - 1);
    else if (local >= width - kFoldEdge)
        *first = qMax(*first, *last - kFoldStep + 1);
}

} // namespace

QSet<int> DiffCanvas::pinnedRows(int fileIndex) const
{
    QSet<int> open = m_open.value(fileIndex);
    QSet<int> hits;
    const FileDiff &file = m_doc.files.at(fileIndex);
    for (int index = 0; index < file.rows.size(); ++index) {
        const DiffRow &row = file.rows.at(index);
        if (notedRow(file, row, m_notes))
            open.insert(index);
        if (searchedRow(row, m_search))
            hits.insert(index);
    }
    return unfoldHits(file, open, hits);
}

void DiffCanvas::showHidden(int file, int first, int last)
{
    if (file < 0 || file >= m_open.size() || last < first)
        return;
    for (int row = first; row <= last; ++row)
        m_open[file].insert(row);
    relayoutFile(file);
    publishLayout();
}

void DiffCanvas::revealRow(int file, int row)
{
    ensureFile(file);
    for (const Band &band : m_bands) {
        if (band.file == file && band.kind == Band::Fold && row >= band.row && row <= band.end) {
            const int first = band.row;
            const int last = band.end;
            showHidden(file, first, last);
            return;
        }
    }
}

void DiffCanvas::addFoldBand(int fileIndex, const FoldSpan &span, int *y)
{
    m_bands.push_back(Band{Band::Fold, fileIndex, span.first, *y, m_rowH});
    m_bands.last().end = span.last;
    *y += m_rowH;
}

void DiffCanvas::addCodeBand(int fileIndex, int rowIndex, bool single, int *y)
{
    const FileDiff &file = m_doc.files.at(fileIndex);
    const DiffRow &row = file.rows.at(rowIndex);
    const int height = rowReady(fileIndex, row) ? rowHeight(row, single) : guessHigh(row, single, file.path());
    m_bands.push_back(Band{Band::Row, fileIndex, rowIndex, *y, height});
    *y += height;
}

void DiffCanvas::addPairBands(int fileIndex, bool single, int *y)
{
    const FileDiff &file = m_doc.files.at(fileIndex);
    const QList<FoldSpan> folds = foldSpans(file, pinnedRows(fileIndex));
    int foldAt = 0;
    for (int rowIndex = 0; rowIndex < m_doc.files.at(fileIndex).rows.size();) {
        if (foldAt < folds.size() && folds.at(foldAt).first == rowIndex) {
            addFoldBand(fileIndex, folds.at(foldAt), y);
            rowIndex = folds.at(foldAt).last + 1;
            ++foldAt;
            continue;
        }
        addCodeBand(fileIndex, rowIndex, single, y);
        ++rowIndex;
    }
}

void DiffCanvas::addRowBands(int fileIndex, int *y)
{
    const bool single = m_doc.files.at(fileIndex).singlePane();
    if (!single && fileWritten(fileIndex))
        addLooseBands(fileIndex, y);
    else
        addPairBands(fileIndex, single, y);
}

void DiffCanvas::foldHit(const Band &band, int x, int *first, int *last) const
{
    int origin = 0;
    int width = viewport()->width();
    if (band.split) {
        bool left = false;
        origin = sideOrigin(false, x, &left);
        width = left ? pairSplit(width) : width - origin;
    }
    foldSpan(x - origin, width, first, last);
}

bool DiffCanvas::openFold(const Band *band, int x)
{
    if (!band || band->kind != Band::Fold)
        return false;
    int first = band->row;
    int last = band->end;
    foldHit(*band, x, &first, &last);
    showHidden(band->file, first, last);
    return true;
}


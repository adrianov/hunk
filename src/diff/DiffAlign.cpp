// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffLoose.hpp"

#include <QAction>
#include <QMenu>
#include <QScrollBar>

namespace {

int visualLines(const QList<Piece> &pieces)
{
    int lines = 0;
    for (const Piece &piece : pieces)
        lines += piece.newLine ? 1 : 0;
    return lines > 0 ? lines : 1;
}

} // namespace

int DiffCanvas::sideHigh(const DiffRow &row, bool old) const
{
    return visualLines(old ? row.leftPiece : row.rightPiece) * m_rowH;
}

void DiffCanvas::setWritten(const QStringList &paths)
{
    const QSet<QString> next(paths.begin(), paths.end());
    if (m_written == next)
        return;
    m_written = next;
    if (m_doc.files.isEmpty())
        return;
    const int y = scrollTop();
    rebuild();
    setScrollTop(y);
}

QStringList DiffCanvas::writtenPaths() const
{
    return QStringList(m_written.begin(), m_written.end());
}

bool DiffCanvas::fileWritten(int fileIndex) const
{
    if (fileIndex < 0 || fileIndex >= m_doc.files.size())
        return false;
    return m_written.contains(m_doc.files.at(fileIndex).path());
}

void DiffCanvas::toggleWritten(const QString &path)
{
    if (path.isEmpty())
        return;
    if (m_written.contains(path))
        m_written.remove(path);
    else
        m_written.insert(path);
    const int file = fileNamed(m_doc, path);
    if (file >= 0) {
        const int y = scrollTop();
        relayoutFile(file);
        setScrollTop(y);
    }
    emit writtenChanged(writtenPaths());
}

const DiffCanvas::Band *DiffCanvas::bandAt(int y) const
{
    const Band *split = nullptr;
    for (const Band &band : m_bands) {
        if (y < band.y || y >= band.y + band.h)
            continue;
        if (!band.split)
            return &band;
        if (!split)
            split = &band;
    }
    return split;
}

const DiffCanvas::Band *DiffCanvas::paneBand(int x, int y) const
{
    for (const Band &band : m_bands) {
        if (y < band.y || y >= band.y + band.h)
            continue;
        if (!band.split)
            return &band;
        bool left = false;
        sideOrigin(false, x, &left);
        if (band.old == left)
            return &band;
    }
    return nullptr;
}

bool DiffCanvas::bandHere(const Band &band, int file, int row, bool old) const
{
    if (band.file != file || band.row != row)
        return false;
    return !band.split || band.old == old;
}

void DiffCanvas::paneRect(const Band &band, int viewW, int *x, int *w) const
{
    if (!band.split) {
        *x = 0;
        *w = viewW;
        return;
    }
    const int paneW = pairSplit(viewW);
    *x = band.old ? 0 : paneW;
    *w = band.old ? paneW : viewW - paneW;
}

void DiffCanvas::addLoosePad(int fileIndex, bool old, int from, int end)
{
    if (from >= end)
        return;
    Band band{Band::Pad, fileIndex, -1, from, end - from};
    band.split = true;
    band.old = old;
    m_bands.push_back(band);
}

void DiffCanvas::addLooseSide(int fileIndex, bool old, int *y)
{
    const FileDiff &file = m_doc.files.at(fileIndex);
    for (const SideStep &step : sideSteps(file, pinnedRows(fileIndex), old)) {
        if (step.fold) {
            Band band{Band::Fold, fileIndex, step.row, *y, m_rowH};
            band.end = step.last;
            band.split = true;
            band.old = old;
            m_bands.push_back(band);
            *y += m_rowH;
            continue;
        }
        const DiffRow &row = file.rows.at(step.row);
        const int height = rowReady(fileIndex, row) ? sideHigh(row, old) : guessSide(row, old, file.path());
        Band band{Band::Row, fileIndex, step.row, *y, height};
        band.split = true;
        band.old = old;
        m_bands.push_back(band);
        *y += height;
    }
}

void DiffCanvas::addLooseBands(int fileIndex, int *y)
{
    const int start = *y;
    int leftY = start;
    int rightY = start;
    addLooseSide(fileIndex, true, &leftY);
    addLooseSide(fileIndex, false, &rightY);
    const int end = qMax(leftY, rightY);
    addLoosePad(fileIndex, true, leftY, end);
    addLoosePad(fileIndex, false, rightY, end);
    *y = end;
}

QAction *DiffCanvas::addAlignAction(QMenu *menu, const QString &path)
{
    menu->addSeparator();
    const int file = fileNamed(m_doc, path);
    const bool written = fileWritten(file);
    QAction *action = menu->addAction(written ? QStringLiteral("Align Changes") : QStringLiteral("Show File as Written"));
    action->setEnabled(file >= 0 && !m_doc.files.at(file).singlePane());
    return action;
}

bool DiffCanvas::takeAlign(const QAction *picked, QAction *align, const QString &path)
{
    if (picked != align)
        return false;
    toggleWritten(path);
    return true;
}

bool DiffCanvas::reviewAsk(const QPoint &global, int *file, int *row, bool *oldSide) const
{
    const Band *band = menuBand(global);
    if (!band || band->kind != Band::Row || band->file < 0 || band->file >= m_doc.files.size())
        return false;
    bool left = false;
    sideOrigin(m_doc.files.at(band->file).singlePane(), viewport()->mapFromGlobal(global).x(), &left);
    *file = band->file;
    *row = band->row;
    *oldSide = left;
    return true;
}

QAction *DiffCanvas::addReviewAction(QMenu *menu, const QPoint &global)
{
    const Band *band = menuBand(global);
    QAction *action = menu->addAction(QStringLiteral("Add Review"));
    action->setEnabled(band && band->kind == Band::Row);
    return action;
}

bool DiffCanvas::takeReview(const QAction *picked, QAction *review, const QPoint &global)
{
    if (picked != review)
        return false;
    int file = -1;
    int row = -1;
    bool oldSide = false;
    if (reviewAsk(global, &file, &row, &oldSide))
        emit commentRequested(file, row, oldSide);
    return true;
}

void DiffCanvas::runPaneMenu(QMenu *menu, QAction *copy, QAction *diff, const QPoint &global)
{
    QAction *review = addReviewAction(menu, global);
    QString query;
    QAction *find = addTextSearch(menu, &query);
    int file = -1;
    QList<RevertPick> picks;
    QAction *revert = prepareRevert(menu, global, &file, &picks);
    const QString path = menuPath(global);
    QAction *blame = addBlameAction(menu, path);
    QAction *align = addAlignAction(menu, path);
    QAction *pic = addPicAction(menu, global);
    QAction *picked = menu->exec(global);
    if (takeReview(picked, review, global))
        return;
    if (blame && picked == blame) {
        emit blameRequested(path);
        return;
    }
    if (takeAlign(picked, align, path))
        return;
    if (takePicMenu(picked, pic, global))
        return;
    takePane(picked, copy, diff, find, query, revert, file, picks);
}

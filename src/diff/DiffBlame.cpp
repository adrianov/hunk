// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"
#include "GitBlame.hpp"

#include <QAction>
#include <QFontMetrics>
#include <QMenu>
#include <QPainter>
#include <QTextDocument>

namespace {

QColor blameTint(const QString &hash, int tone)
{
    const bool dark = kBg.lightness() < 128;
    if (hash.isEmpty() || hash.startsWith(QLatin1String("0000000")))
        return dark ? QColor(70, 70, 40, 160) : QColor(255, 250, 200, 220);
    QColor color;
    color.setHsv((tone % kBlameTones) * (360 / kBlameTones), dark ? 70 : 95, dark ? 85 : 235, dark ? 180 : 220);
    return color;
}

QString blameTip(const BlameLine &line)
{
    QString tip = line.label;
    if (!line.mail.isEmpty())
        tip += QLatin1Char('\n') + line.mail;
    if (!line.summary.isEmpty())
        tip += QLatin1Char('\n') + line.summary;
    return tip.isEmpty() ? tip : Qt::convertFromPlainText(tip);
}

void paintBlameLabel(QPainter &painter, const QFont &font, const QRect &rect, const QString &label)
{
    if (label.isEmpty())
        return;
    painter.setFont(font);
    painter.setPen(kMuted);
    painter.drawText(rect, Qt::AlignLeft | Qt::AlignVCenter,
                     QFontMetrics(font).elidedText(label, Qt::ElideRight, rect.width()));
}

int blameIndex(const DiffDoc &doc, const QString &path)
{
    for (int index = 0; index < doc.files.size(); ++index) {
        if (doc.files.at(index).path() == path)
            return index;
    }
    return -1;
}

} // namespace

int DiffCanvas::blameWidth(const QString &path) const
{
    return m_blame.contains(path) ? m_blameW : 0;
}

int DiffCanvas::sideMargin(const QString &path) const
{
    return m_gutterW + blameWidth(path);
}

const BlameLine *DiffCanvas::blameAt(const QString &path, int number, bool oldSide) const
{
    if (number <= 0)
        return nullptr;
    const auto found = m_blame.constFind(path);
    if (found == m_blame.cend())
        return nullptr;
    const BlameFile &file = oldSide ? found->left : found->right;
    if (number >= file.lines.size())
        return nullptr;
    const BlameLine &line = file.lines.at(number);
    return line.hash.isEmpty() ? nullptr : &line;
}

void DiffCanvas::relayoutBlame()
{
    const int y = scrollTop();
    dropPieces();
    rebuild();
    setScrollTop(y);
}

void DiffCanvas::applyBlameWidth(const QString &path, bool spanChanged)
{
    if (spanChanged) {
        relayoutBlame();
        return;
    }
    const int index = blameIndex(m_doc, path);
    if (index < 0 || index >= m_doc.files.size()) {
        viewport()->update();
        return;
    }
    for (DiffRow &row : m_doc.files[index].rows) {
        row.leftPiece.clear();
        row.rightPiece.clear();
    }
    const int y = scrollTop();
    relayoutFile(index);
    setScrollTop(y);
    publishLayout();
}

void DiffCanvas::awaitBlame(const QString &path)
{
    m_blameWait.insert(path);
}

void DiffCanvas::setBlame(const QString &path, const BlameSides &blame)
{
    if (path.isEmpty())
        return;
    m_blameWait.remove(path);
    const bool had = m_blame.contains(path);
    BlameSides ready = blame;
    fillBlameLabels(&ready.left);
    fillBlameLabels(&ready.right);
    m_blame.insert(path, ready);
    if (had)
        viewport()->update();
    else
        applyBlameWidth(path, m_blame.size() == 1);
}

void DiffCanvas::clearBlame(const QString &path)
{
    m_blameWait.remove(path);
    if (!m_blame.remove(path))
        return;
    applyBlameWidth(path, m_blame.isEmpty());
}

void DiffCanvas::clearAllBlame()
{
    m_blameWait.clear();
    if (m_blame.isEmpty())
        return;
    m_blame.clear();
    relayoutBlame();
}

bool DiffCanvas::blameHit(const FileDiff &file, int x, bool *oldSide) const
{
    const int width = blameWidth(file.path());
    if (width <= 0)
        return false;
    bool left = false;
    const int origin = sideOrigin(file.singlePane(), x, &left);
    if (oldSide)
        *oldSide = left;
    const int local = x - origin;
    return local >= m_gutterW && local < m_gutterW + width;
}

void DiffCanvas::hoverBlame(const Band *band, int x)
{
    QString tip;
    if (band && band->kind == Band::Row && band->file >= 0 && band->file < m_doc.files.size()) {
        const FileDiff &file = m_doc.files.at(band->file);
        bool oldSide = false;
        const DiffRow &row = file.rows.at(band->row);
        const int number = blameHit(file, x, &oldSide) ? (oldSide ? row.leftNum : row.rightNum) : 0;
        const BlameLine *line = blameAt(file.path(), number, oldSide);
        if (line)
            tip = blameTip(*line);
    }
    if (toolTip() != tip)
        setToolTip(tip);
}

void DiffCanvas::paintBlame(QPainter &painter, int cellX, int top, int height, int number, const QString &path,
                            bool oldSide)
{
    const int width = blameWidth(path);
    const BlameLine *line = blameAt(path, number, oldSide);
    if (width <= 0 || !line)
        return;
    const int left = cellX + m_gutterW;
    painter.fillRect(left, top, width, height, blameTint(line->hash, line->tone));
    paintBlameLabel(painter, m_mono, QRect(left + 6, top, width - 10, height), line->label);
}

QAction *DiffCanvas::addBlameAction(QMenu *menu, const QString &path)
{
    if (path.isEmpty())
        return nullptr;
    menu->addSeparator();
    const bool on = m_blame.contains(path) || m_blameWait.contains(path);
    return menu->addAction(on ? QStringLiteral("Hide Git Blame") : QStringLiteral("Show Git Blame"));
}

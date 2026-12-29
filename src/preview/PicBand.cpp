// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "BinRead.hpp"
#include "DiffColors.hpp"
#include "PicRead.hpp"

#include <QPainter>
#include <QPointer>
#include <QStringList>
#include <QThreadPool>

QString DiffCanvas::picKey(int fileIndex) const
{
    const FileDiff &file = m_doc.files.at(fileIndex);
    const QStringList parts{file.path(), file.oldPath, m_leftRev, m_rightRev, QString::number(file.modified)};
    return parts.join(QLatin1Char('\n'));
}

void DiffCanvas::armPic(int fileIndex)
{
    const QString key = picKey(fileIndex);
    if (m_picBy.contains(key) || m_picWait.contains(key))
        return;
    m_picWait.insert(key);
    const FileDiff file = m_doc.files.at(fileIndex);
    const QString root = m_root;
    const QString left = m_leftRev;
    const QString right = m_rightRev;
    QPointer<DiffCanvas> alive(this);
    QThreadPool::globalInstance()->start([alive, file, root, left, right, key] {
        const PicRaw raw = readPics(file, root, left, right);
        if (!alive)
            return;
        QMetaObject::invokeMethod(
            alive.data(),
            [alive, raw, key] {
                if (alive)
                    alive->takePic(key, showPics(raw, alive->devicePixelRatioF()));
            },
            Qt::QueuedConnection);
    });
}

int DiffCanvas::picIndex(const QString &key) const
{
    for (int index = 0; index < m_doc.files.size(); ++index) {
        if (picKey(index) == key)
            return index;
    }
    return -1;
}

void DiffCanvas::takePic(const QString &key, const PicSides &pics)
{
    m_picWait.remove(key);
    const int fileIndex = picIndex(key);
    if (fileIndex < 0)
        return;
    m_picBy.insert(key, pics);
    const int y = scrollTop();
    relayoutFile(fileIndex);
    setScrollTop(y);
    publishLayout();
    if (m_picFull == fileIndex)
        openPicZoom(fileIndex);
    else
        hoverLoaded();
}

void DiffCanvas::setRevs(const QString &left, const QString &right)
{
    m_leftRev = left;
    m_rightRev = right;
    m_picBy.clear();
    m_picWait.clear();
    m_binBy.clear();
    m_binWait.clear();
    dropMarkdown();
    hidePicZoom();
}

QString DiffCanvas::picNote(int fileIndex)
{
    const FileDiff &file = m_doc.files.at(fileIndex);
    const QString key = picKey(fileIndex);
    if (!imageFile(file) || !m_picBy.contains(key))
        return {};
    return picInfo(m_picBy.value(key));
}

QString DiffCanvas::headerNote(int fileIndex)
{
    if (binaryNote(m_doc.files.at(fileIndex)))
        return binNote(fileIndex);
    return picNote(fileIndex);
}

int DiffCanvas::picSplit(const FileDiff &file, int viewW) const
{
    return file.singlePane() ? 0 : pairSplit(qMax(1, viewW));
}

int DiffCanvas::noteHigh(int fileIndex)
{
    const FileDiff &file = m_doc.files.at(fileIndex);
    if (binaryNote(file))
        return binHigh(fileIndex);
    if (!imageFile(file))
        return m_rowH;
    armPic(fileIndex);
    const QString key = picKey(fileIndex);
    if (!m_picBy.contains(key))
        return m_rowH;
    const int wide = qMax(1, m_viewW);
    return qMax(m_rowH, picBandHeight(m_picBy.value(key), picSplit(file, wide), wide));
}

namespace {

QString noteCaption(const FileDiff &file)
{
    if (imageFile(file) || binaryNote(file))
        return QStringLiteral("Loading…");
    if (file.binary)
        return QStringLiteral("Binary file");
    return QStringLiteral("No line changes");
}

} // namespace

bool DiffCanvas::paintLoaded(QPainter &painter, const Band &band, const FileDiff &file, int viewW)
{
    if (!imageFile(file))
        return false;
    const QString key = picKey(band.file);
    if (!m_picBy.contains(key))
        return false;
    paintPicBand(&painter, QRect(0, band.y, viewW, band.h), picSplit(file, viewW), m_picBy.value(key),
                 noteInset(file));
    return true;
}

int DiffCanvas::noteInset(const FileDiff &file) const
{
    return file.rows.isEmpty() ? blameWidth(file.path()) : 0;
}

void DiffCanvas::paintNoteBlame(QPainter &painter, const Band &band, const FileDiff &file, int viewW)
{
    if (noteInset(file) <= 0)
        return;
    const int split = file.singlePane() ? 0 : pairSplit(viewW);
    if (!file.singlePane())
        paintBlame(painter, 0, band.y, band.h, 1, band.file, file.path(), true);
    paintBlame(painter, split, band.y, band.h, 1, band.file, file.path(), false);
}

void DiffCanvas::paintNoteText(QPainter &painter, const Band &band, const FileDiff &file, int viewW)
{
    painter.setPen(kMuted);
    painter.setFont(font());
    const int inset = noteInset(file);
    painter.drawText(QRect(12 + inset, band.y, viewW - 16 - inset, band.h), Qt::AlignVCenter | Qt::AlignLeft,
                     noteCaption(file));
}

void DiffCanvas::paintNoteBand(QPainter &painter, const Band &band, const FileDiff &file, int viewW)
{
    if (renderedFile(band.file)) {
        paintRendered(painter, band, file, viewW);
        return;
    }
    if (!paintLoaded(painter, band, file, viewW) && !paintBin(painter, band, file, viewW))
        paintNoteText(painter, band, file, viewW);
    paintNoteBlame(painter, band, file, viewW);
}

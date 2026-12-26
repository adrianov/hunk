// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "PicRead.hpp"
#include "PicZoom.hpp"

#include <QAction>
#include <QMenu>
#include <QScrollBar>

void DiffCanvas::armPicZoom()
{
    m_picZoom = new PicZoom(viewport());
    m_picZoom->closed = [this] {
        m_picFull = -1;
        setFocus();
    };
}

void DiffCanvas::placePicZoom()
{
    if (m_picZoom)
        m_picZoom->setGeometry(viewport()->rect());
}

void DiffCanvas::hidePicZoom()
{
    m_picFull = -1;
    if (m_picZoom)
        m_picZoom->hide();
}

int DiffCanvas::picAt(int x, int y) const
{
    const Band *band = paneBand(x, y);
    if (!band || band->kind != Band::Note || band->file < 0 || band->file >= m_doc.files.size())
        return -1;
    const FileDiff &file = m_doc.files.at(band->file);
    if (!imageFile(file) || !m_picBy.contains(picKey(band->file)))
        return -1;
    return band->file;
}

bool DiffCanvas::openPicZoom(int file)
{
    if (file < 0 || file >= m_doc.files.size() || !imageFile(m_doc.files.at(file)))
        return false;
    const QString key = picKey(file);
    if (!m_picBy.contains(key) || !m_picZoom)
        return false;
    m_picFull = file;
    placePicZoom();
    m_picZoom->showPics(m_picBy.value(key));
    m_picZoom->show();
    m_picZoom->raise();
    m_picZoom->setFocus();
    return true;
}

bool DiffCanvas::pressPic(const Band *band)
{
    return band && band->kind == Band::Note && openPicZoom(band->file);
}

int DiffCanvas::picMenuAt(const QPoint &global) const
{
    const QPoint local = viewport()->mapFromGlobal(global);
    const int scroll = verticalScrollBar()->value();
    if (stickyZone(local.y(), scroll) || !viewport()->rect().contains(local))
        return -1;
    return picAt(local.x(), local.y() + scroll);
}

QAction *DiffCanvas::addPicAction(QMenu *menu, const QPoint &global)
{
    if (picMenuAt(global) < 0)
        return nullptr;
    menu->addSeparator();
    return menu->addAction(QStringLiteral("Show Full Size"));
}

bool DiffCanvas::takePicMenu(const QAction *picked, QAction *pic, const QPoint &global)
{
    if (!pic || picked != pic)
        return false;
    return openPicZoom(picMenuAt(global));
}

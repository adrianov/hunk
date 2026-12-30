// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffColors.hpp"
#include "MdGrab.hpp"
#include "MdRead.hpp"

#include <QStringList>

namespace {

constexpr int kRenderedHigh = 320;

int imageHigh(const QImage &image)
{
    if (image.isNull())
        return 0;
    return qMax(1, qRound(image.height() / image.devicePixelRatio()));
}

} // namespace

bool DiffCanvas::renderedFile(int file) const
{
    return file >= 0 && file < m_doc.files.size() && previewFile(m_doc.files.at(file))
        && m_rendered.contains(m_doc.files.at(file).path());
}

QString DiffCanvas::mdKey(int file) const
{
    const FileDiff &doc = m_doc.files.at(file);
    const int viewW = qMax(1, viewport()->width());
    const int split = doc.singlePane() || doc.removed ? 0 : pairSplit(viewW);
    return QStringList{doc.path(), QString::number(doc.modified), QString::number(doc.adds), QString::number(doc.dels),
                       QString::number(split), QString::number(viewW), QString::number(kBg.lightness() < 128)}
        .join(QLatin1Char('\n'));
}

bool DiffCanvas::needMd(int file, const QString &key) const
{
    return m_mdGrab && renderedFile(file) && !m_mdBy.contains(key) && !m_mdWait.contains(key);
}

void DiffCanvas::armMd(int file)
{
    // Plain Project files read their body lazily; grabbing before it lands would
    // render an empty page and a stub band. Load first, then key and queue the grab.
    loadPending(&m_doc.files[file], m_root);
    const QString key = renderedFile(file) ? mdKey(file) : QString();
    if (!needMd(file, key))
        return;
    m_mdWait.insert(key);
    const FileDiff &doc = m_doc.files.at(file);
    const int viewW = qMax(1, viewport()->width());
    const bool one = doc.singlePane() || doc.removed;
    const int split = one ? viewW : pairSplit(viewW);
    m_mdGrab->grab(key, readFile(doc, m_root), split, one ? viewW : viewW - split);
}

void DiffCanvas::takeMd(const QString &key, const MdShot &shot)
{
    m_mdWait.remove(key);
    m_mdBy.insert(key, shot);
    const int y = scrollTop();
    for (int file = 0; file < m_doc.files.size(); ++file) {
        if (renderedFile(file) && mdKey(file) == key)
            relayoutFile(file);
    }
    setScrollTop(y);
    publishLayout();
}

void DiffCanvas::dropMarkdown()
{
    m_mdBy.clear();
    m_mdWait.clear();
    m_mdTextBy.clear();
    hideMdViews();
    if (m_mdGrab)
        m_mdGrab->cancel();
}

int DiffCanvas::renderedHigh(int file)
{
    armMd(file);
    const QString key = mdKey(file);
    if (!m_mdBy.contains(key))
        return kRenderedHigh;
    const MdShot &shot = m_mdBy.value(key);
    return qMax(m_rowH, qMax(imageHigh(shot.left), imageHigh(shot.right)));
}

bool DiffCanvas::hasFile(const QString &path) const
{
    return fileNamed(m_doc, path) >= 0;
}

bool DiffCanvas::renderedReady(const QString &path)
{
    const int file = fileNamed(m_doc, path);
    if (!renderedFile(file))
        return false;
    armMd(file);
    return m_mdBy.contains(mdKey(file));
}

void DiffCanvas::setRendered(const QString &path, bool on)
{
    if (path.isEmpty() || m_rendered.contains(path) == on)
        return;
    if (on)
        m_rendered.insert(path);
    else
        m_rendered.remove(path);
    const int file = fileNamed(m_doc, path);
    if (file < 0)
        return;
    const int y = scrollTop();
    relayoutFile(file);
    setScrollTop(y);
    publishLayout();
}

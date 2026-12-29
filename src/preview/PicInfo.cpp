// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicRead.hpp"

#include <QLocale>

namespace {

QString picSize(const QSize &px)
{
    if (px.isEmpty())
        return {};
    return QString::number(px.width()) + QStringLiteral("×") + QString::number(px.height());
}

QString picSide(const QSize &px, qint64 bytes)
{
    const QString dims = picSize(px);
    if (bytes < 0)
        return dims;
    const QString size = QLocale::system().formattedDataSize(bytes);
    return dims.isEmpty() ? size : dims + QStringLiteral("  ") + size;
}

} // namespace

QString picInfo(const PicSides &pics)
{
    const QString left = picSide(pics.leftPx, pics.leftBytes);
    const QString right = picSide(pics.rightPx, pics.rightBytes);
    if (left.isEmpty())
        return right;
    if (right.isEmpty() || left == right)
        return left;
    return left + QStringLiteral(" → ") + right;
}

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "BinCaption.hpp"

#include <QLocale>

QString binSize(qint64 bytes)
{
    if (bytes < 0)
        return {};
    return QLocale::system().formattedDataSize(bytes);
}

QString binCaption(const BinSide &side)
{
    const QString size = binSize(side.bytes);
    const QString kind = side.kind.isEmpty() ? QStringLiteral("Binary file") : side.kind;
    const QString text = size.isEmpty() ? kind : kind + QStringLiteral("  ") + size;
    return side.note.isEmpty() ? text : text + QLatin1Char('\n') + side.note;
}

QString binInfo(const BinSides &bins)
{
    const QString left = binSize(bins.left.bytes);
    const QString right = binSize(bins.right.bytes);
    if (left.isEmpty())
        return right;
    if (right.isEmpty() || left == right)
        return left;
    return left + QStringLiteral(" → ") + right;
}

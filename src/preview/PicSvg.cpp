// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicCode.hpp"

#include <QPainter>
#include <QSvgRenderer>

namespace {

constexpr int kSvgMin = 256;
constexpr int kSvgMax = 2048;

QSize svgBox(const QSvgRenderer &svg)
{
    QSize size = svg.defaultSize();
    if (size.width() >= 1 && size.height() >= 1)
        return size;
    const QRectF box = svg.viewBoxF();
    return QSize(qMax(1, qRound(box.width())), qMax(1, qRound(box.height())));
}

QSize scaledSvg(QSize size, int longer, int target)
{
    return QSize(qMax(1, size.width() * target / longer), qMax(1, size.height() * target / longer));
}

QSize svgRaster(QSize size)
{
    const int longer = qMax(size.width(), size.height());
    if (longer < 1)
        return QSize(kSvgMin, kSvgMin);
    if (longer < kSvgMin)
        return scaledSvg(size, longer, kSvgMin);
    return longer > kSvgMax ? scaledSvg(size, longer, kSvgMax) : size;
}

} // namespace

bool svgBytes(const QByteArray &bytes)
{
    const QByteArray head = bytes.left(2048).trimmed();
    return head.contains("<svg") || head.contains("<SVG");
}

QImage readSvg(const QByteArray &bytes)
{
    QSvgRenderer svg(bytes);
    if (!svg.isValid())
        return {};
    const QSize size = svgRaster(svgBox(svg));
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    svg.render(&painter);
    return image;
}

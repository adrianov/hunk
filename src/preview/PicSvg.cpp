// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicCode.hpp"

#include <QLoggingCategory>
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

void muteSvgLog()
{
    static const bool once = [] {
        QLoggingCategory::setFilterRules(QStringLiteral("qt.svg.warning=false"));
        return true;
    }();
    Q_UNUSED(once);
}

bool blankImage(const QImage &image)
{
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(image.pixel(x, y)) > 0)
                return false;
        }
    }
    return true;
}

int dataEnd(const QByteArray &bytes, int from)
{
    const int single = bytes.indexOf('\'', from);
    const int twice = bytes.indexOf('"', from);
    if (single < 0)
        return twice;
    if (twice < 0)
        return single;
    return qMin(single, twice);
}

QImage embedImage(const QByteArray &bytes)
{
    const int data = bytes.indexOf("data:image/");
    const int mark = data < 0 ? -1 : bytes.indexOf("base64,", data);
    if (mark < 0)
        return {};
    const int from = mark + 7;
    const int end = dataEnd(bytes, from);
    if (end < 0)
        return {};
    QImage image;
    image.loadFromData(QByteArray::fromBase64(bytes.mid(from, end - from)));
    return image;
}

QImage paintSvg(QSvgRenderer &svg)
{
    const QSize size = svgRaster(svgBox(svg));
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    svg.render(&painter);
    return image;
}

QImage fitEmbed(const QImage &embed)
{
    const QSize size = svgRaster(embed.size());
    return size == embed.size() ? embed : embed.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

} // namespace

bool svgBytes(const QByteArray &bytes)
{
    const QByteArray head = bytes.left(2048).trimmed();
    return head.contains("<svg") || head.contains("<SVG");
}

QImage readSvg(const QByteArray &bytes)
{
    muteSvgLog();
    QSvgRenderer svg(bytes);
    const QImage painted = svg.isValid() ? paintSvg(svg) : QImage();
    if (!painted.isNull() && !blankImage(painted))
        return painted;
    const QImage embed = embedImage(bytes);
    return embed.isNull() ? painted : fitEmbed(embed);
}

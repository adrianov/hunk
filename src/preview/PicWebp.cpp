// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicCode.hpp"

#include <webp/decode.h>

namespace {

QImage takeRgba(uint8_t *rgba, int width, int height)
{
    const QImage image = QImage(rgba, width, height, width * 4, QImage::Format_RGBA8888).copy();
    WebPFree(rgba);
    return image;
}

} // namespace

bool webpBytes(const QByteArray &bytes)
{
    return bytes.size() >= 12 && bytes.startsWith("RIFF") && bytes.mid(8, 4) == "WEBP";
}

QImage readWebp(const QByteArray &bytes)
{
    int width = 0;
    int height = 0;
    const auto *data = reinterpret_cast<const uint8_t *>(bytes.constData());
    if (!WebPGetInfo(data, size_t(bytes.size()), &width, &height))
        return {};
    uint8_t *rgba = WebPDecodeRGBA(data, size_t(bytes.size()), &width, &height);
    return rgba ? takeRgba(rgba, width, height) : QImage();
}

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicCode.hpp"

#include <avif/avif.h>

namespace {

QImage rgbImage(avifImage *src)
{
    avifRGBImage rgb;
    avifRGBImageSetDefaults(&rgb, src);
    rgb.format = AVIF_RGB_FORMAT_RGBA;
    rgb.depth = 8;
    if (avifRGBImageAllocatePixels(&rgb) != AVIF_RESULT_OK)
        return {};
    QImage image;
    if (avifImageYUVToRGB(src, &rgb) == AVIF_RESULT_OK) {
        image = QImage(rgb.pixels, int(rgb.width), int(rgb.height), int(rgb.rowBytes), QImage::Format_RGBA8888)
                    .copy();
    }
    avifRGBImageFreePixels(&rgb);
    return image;
}

QImage decodeAvif(avifDecoder *decoder, const QByteArray &bytes)
{
    if (avifDecoderSetIOMemory(decoder, reinterpret_cast<const uint8_t *>(bytes.constData()), size_t(bytes.size()))
        != AVIF_RESULT_OK)
        return {};
    if (avifDecoderParse(decoder) != AVIF_RESULT_OK || avifDecoderNextImage(decoder) != AVIF_RESULT_OK)
        return {};
    return rgbImage(decoder->image);
}

} // namespace

namespace {

bool avifBrand(const QByteArray &brand)
{
    return brand == "avif" || brand == "avis";
}

int ftypEnd(const QByteArray &bytes)
{
    const int box = (uchar(bytes.at(0)) << 24) | (uchar(bytes.at(1)) << 16) | (uchar(bytes.at(2)) << 8)
        | uchar(bytes.at(3));
    return box >= 16 ? qMin(bytes.size(), box) : 0;
}

} // namespace

bool avifBytes(const QByteArray &bytes)
{
    if (bytes.size() < 16 || bytes.mid(4, 4) != "ftyp")
        return false;
    if (avifBrand(bytes.mid(8, 4)))
        return true;
    for (int at = 16; at + 4 <= ftypEnd(bytes); at += 4) {
        if (avifBrand(bytes.mid(at, 4)))
            return true;
    }
    return false;
}

QImage readAvif(const QByteArray &bytes)
{
    if (bytes.isEmpty())
        return {};
    avifDecoder *decoder = avifDecoderCreate();
    if (!decoder)
        return {};
    const QImage image = decodeAvif(decoder, bytes);
    avifDecoderDestroy(decoder);
    return image;
}

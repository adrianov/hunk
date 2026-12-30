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

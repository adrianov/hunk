// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicJpeg.hpp"

namespace {

bool jpegBytes(const QByteArray &bytes)
{
    return bytes.size() >= 2 && uchar(bytes.at(0)) == 0xff && uchar(bytes.at(1)) == 0xd8;
}

bool jpegSof(int marker)
{
    return marker >= 0xc0 && marker <= 0xcf && marker != 0xc4 && marker != 0xc8 && marker != 0xcc;
}

bool jpegBare(int marker)
{
    return marker == 0x01 || marker == 0xd8 || (marker >= 0xd0 && marker <= 0xd7);
}

int jpegMarkAt(const QByteArray &bytes, int *at)
{
    while (*at < bytes.size()) {
        if (uchar(bytes.at(*at)) != 0xff) {
            ++*at;
            continue;
        }
        ++*at;
        if (*at < bytes.size() && uchar(bytes.at(*at)) != 0xff)
            return uchar(bytes.at((*at)++));
    }
    return -1;
}

int jpegSegLen(const QByteArray &bytes, int at)
{
    if (at + 1 >= bytes.size())
        return 0;
    return (int(uchar(bytes.at(at))) << 8) + uchar(bytes.at(at + 1));
}

// True when the JPEG has a start-of-frame. Qt warns twice when it does not.
bool jpegImage(const QByteArray &bytes)
{
    for (int at = 2; at < bytes.size();) {
        const int marker = jpegMarkAt(bytes, &at);
        if (marker < 0 || marker == 0xd9 || marker == 0xda)
            return false;
        if (jpegBare(marker))
            continue;
        if (jpegSof(marker))
            return true;
        const int len = jpegSegLen(bytes, at);
        if (len < 2)
            return false;
        at += len;
    }
    return false;
}

} // namespace

bool jpegReady(const QByteArray &bytes)
{
    return !jpegBytes(bytes) || jpegImage(bytes);
}

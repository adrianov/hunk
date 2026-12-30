// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "NibRead.hpp"

// Byte-level plumbing shared by the bplist format layer. Not installed.
struct BplFile {
    const QByteArray &bytes;
    QList<BplNode> *objects = nullptr;
    qint64 table = 0; // offset table position
    int width = 0;    // offset table entry size
    int refSize = 0;  // object reference size
    int count = 0;

    quint64 valueAt(qint64 at, int size) const
    {
        quint64 out = 0;
        for (int i = 0; i < size && at + i >= 0 && at + i < bytes.size(); ++i)
            out = (out << 8) | static_cast<quint8>(bytes.at(static_cast<int>(at + i)));
        return out;
    }

    qint64 objectAt(int index) const
    {
        if (index < 0 || index >= count)
            return -1;
        return static_cast<qint64>(valueAt(table + static_cast<qint64>(index) * width, width));
    }

    quint64 refAt(qint64 at, int i) const { return valueAt(at + static_cast<qint64>(i) * refSize, refSize); }
};

// A length nibble of 0xF is a fill byte followed by the real int marker.
inline quint64 lengthAt(const BplFile &file, int info, qint64 *cursor)
{
    if (info < 0xF)
        return info;
    const quint8 tag = static_cast<quint8>(file.bytes.at(static_cast<int>(*cursor)));
    const int width = 1 << (tag & 0xF);
    ++*cursor;
    const quint64 len = file.valueAt(*cursor, width);
    *cursor += width;
    return len;
}

// IEEE reals: 32 or 64 bits, in place.
inline double realAt(const BplFile &file, qint64 at, int width)
{
    const quint64 bits = file.valueAt(at, width);
    const char *src = reinterpret_cast<const char *>(&bits);
    if (width == 4) {
        float out;
        memcpy(&out, src, sizeof(out));
        return out;
    }
    double out;
    memcpy(&out, src, sizeof(out));
    return out;
}

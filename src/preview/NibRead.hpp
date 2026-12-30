// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QByteArray>
#include <QStringList>

// A decoded binary property list object. The kind values follow the binary
// plist marker nibbles, so parsing casts them straight over.
struct BplNode {
    enum Kind { Null = 0x0, Int = 0x1, Real = 0x2, Date = 0x3, Data = 0x4, Ascii = 0x5, Utf16 = 0x6, Uid = 0x8,
                Array = 0xA, Set = 0xC, Dict = 0xD, Bool_ = 0x10 } kind = Null;
    quint64 num = 0; // int value, uid value, or the element count
    double real = 0;
    QByteArray raw;          // data bytes or string bytes
    QList<int> items;        // array/set/dict entry object indexes
    QList<int> keys;         // dict key object indexes
};

// Parses a binary plist (bplist00). Returns false when the bytes are not one.
bool bplParse(const QByteArray &bytes, QList<BplNode> *objects, int *root);

QString bplText(const BplNode &node, const QList<BplNode> &objects);

// The Interface Builder tree of a .nib keyedobjects archive as caption lines.
// Empty when the bytes are not a nib archive.
QString nibNote(const QByteArray &bytes);

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "NibFile.hpp"

namespace {

int itemLimit = 4096;

// The trailer's sanity envelope: known widths, a plausible table.
bool trailerSane(const BplFile &view, const QByteArray &bytes)
{
    return view.width >= 1 && view.width <= 8 && view.refSize >= 1 && view.refSize <= 8 && view.count >= 1
        && view.count <= 1000000 && view.table >= 8 && view.table < bytes.size();
}

// Reads the five trailer fields. Returns the root object's index.
int readTrailer(const QByteArray &bytes, BplFile *view)
{
    const qint64 tail = bytes.size() - 32;
    const char *t = bytes.constData() + tail;
    view->width = static_cast<quint8>(t[6]);
    view->refSize = static_cast<quint8>(t[7]);
    view->count = static_cast<int>(view->valueAt(tail + 8, 8));
    view->table = static_cast<qint64>(view->valueAt(tail + 24, 8));
    return static_cast<int>(view->valueAt(tail + 16, 8));
}

// Reference lists: arrays keep them in items, dicts split keys and values.
void readRefs(const BplFile &file, qint64 at, int count, QList<int> *out)
{
    for (int i = 0; i < count; ++i)
        out->append(static_cast<int>(file.refAt(at, i)));
}

// A nibble 0 marker holds booleans.
bool parseBool(int info, BplNode *out)
{
    if (info != 0x8 && info != 0x9)
        return false;
    out->kind = BplNode::Bool_;
    out->num = info == 0x9 ? 1 : 0;
    return true;
}

// Ints, reals, dates and UIDs: width from the info nibble.
bool parseNumber(const BplFile &file, int kind, int info, qint64 cursor, BplNode *out)
{
    if (kind == BplNode::Int) {
        out->kind = BplNode::Int;
        out->num = file.valueAt(cursor, 1 << info);
        return true;
    }
    if (kind == BplNode::Real || kind == BplNode::Date) {
        out->kind = static_cast<BplNode::Kind>(kind);
        out->real = realAt(file, cursor, kind == BplNode::Date ? 8 : 1 << info);
        return true;
    }
    if (kind != BplNode::Uid)
        return false;
    out->kind = BplNode::Uid;
    out->num = file.valueAt(cursor, info + 1);
    return true;
}

// Data, ASCII and UTF-16 strings: a length, then the raw bytes.
bool parseString(const BplFile &file, int kind, int info, qint64 *cursor, BplNode *out)
{
    if (kind != BplNode::Data && kind != BplNode::Ascii && kind != BplNode::Utf16)
        return false;
    const quint64 len = lengthAt(file, info, cursor);
    out->kind = static_cast<BplNode::Kind>(kind);
    out->num = len;
    out->raw = file.bytes.mid(static_cast<int>(*cursor), static_cast<int>(len));
    return true;
}

// Arrays, sets and dicts: a count, then that many object references.
bool parseContainer(const BplFile &file, int kind, int info, qint64 *cursor, BplNode *out)
{
    if (kind != BplNode::Array && kind != BplNode::Set && kind != BplNode::Dict)
        return false;
    const quint64 len = lengthAt(file, info, cursor);
    out->kind = static_cast<BplNode::Kind>(kind);
    out->num = len;
    const int take = static_cast<int>(qMin<quint64>(len, itemLimit));
    readRefs(file, *cursor, take, &out->items);
    if (kind == BplNode::Dict) {
        out->keys = out->items;
        out->items.clear();
        readRefs(file, *cursor + static_cast<qint64>(take) * file.refSize, take, &out->items);
    }
    return true;
}

// The value classifiers, tried in marker order.
bool parseValue(const BplFile &file, int kind, int info, qint64 *cursor, BplNode *out)
{
    return parseNumber(file, kind, info, *cursor, out) || parseString(file, kind, info, cursor, out)
        || parseContainer(file, kind, info, cursor, out);
}

// Parses the object at the offset. Unknown markers leave a null node.
int parseOne(const BplFile &file, qint64 at, BplNode *out)
{
    if (at < 8 || at >= file.bytes.size())
        return -1;
    const quint8 tag = static_cast<quint8>(file.bytes.at(static_cast<int>(at)));
    const int kind = tag >> 4;
    const int info = tag & 0xF;
    qint64 cursor = at + 1;
    BplNode node;
    if (kind == 0 && info == 0xF)
        return parseOne(file, cursor, out);
    if (kind == 0)
        parseBool(info, &node);
    else
        parseValue(file, kind, info, &cursor, &node);
    *out = node;
    return 0;
}

} // namespace

bool bplParse(const QByteArray &bytes, QList<BplNode> *objects, int *root)
{
    objects->clear();
    *root = -1;
    if (bytes.size() < 40 || !bytes.startsWith("bplist0"))
        return false;
    BplFile view{bytes, objects};
    const int top = readTrailer(bytes, &view);
    if (!trailerSane(view, bytes))
        return false;
    objects->resize(view.count);
    for (int i = 0; i < view.count; ++i)
        parseOne(view, view.objectAt(i), &(*objects)[i]);
    *root = top < view.count ? top : -1;
    return *root >= 0;
}

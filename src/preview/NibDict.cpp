// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "NibDict.hpp"

// The text of a scalar node; containers and unknown values render empty.
static QString scalarText(const BplNode &node)
{
    switch (node.kind) {
    case BplNode::Bool_:
        return node.num ? QStringLiteral("true") : QStringLiteral("false");
    case BplNode::Int:
        return QString::number(static_cast<qulonglong>(node.num));
    case BplNode::Real:
    case BplNode::Date:
        return QString::number(node.real, 'g', 6);
    case BplNode::Ascii:
        return QString::fromLatin1(node.raw);
    case BplNode::Utf16:
        return QString::fromUtf16(reinterpret_cast<const char16_t *>(node.raw.constData()),
                                  static_cast<qsizetype>(node.raw.size() / 2));
    default:
        return QString();
    }
}

QString bplText(const BplNode &node, const QList<BplNode> &objects)
{
    if (node.kind == BplNode::Uid)
        return node.num < static_cast<quint64>(objects.size())
            ? bplText(objects.at(static_cast<int>(node.num)), objects)
            : QString();
    if (node.kind == BplNode::Array || node.kind == BplNode::Set || node.kind == BplNode::Dict)
        return QString();
    return scalarText(node);
}

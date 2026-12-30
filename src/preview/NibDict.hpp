// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "NibRead.hpp"

// Shared access plumbing over a parsed binary plist object table. Every
// helper resolves through UIDs, so callers can treat the table as a graph.
namespace Nib {

using Table = QList<BplNode>;

inline const BplNode *ref(int index, const Table &objects)
{
    return index >= 0 && index < objects.size() ? &objects.at(index) : nullptr;
}

// The node a UID points at; other kinds resolve to themselves.
inline const BplNode *deref(const BplNode &node, const Table &objects)
{
    return node.kind == BplNode::Uid ? ref(static_cast<int>(node.num), objects) : &node;
}

// The value of one dict key, compared as text (UID keys resolve first).
inline const BplNode *field(const BplNode &node, const QString &key, const Table &objects)
{
    const BplNode *dict = deref(node, objects);
    if (!dict || dict->kind != BplNode::Dict)
        return nullptr;
    for (int at = 0; at < dict->keys.size() && at < dict->items.size(); ++at) {
        if (bplText(objects.at(dict->keys.at(at)), objects) == key)
            return ref(dict->items.at(at), objects);
    }
    return nullptr;
}

// The entries of an archived NSArray/NSMutableArray/NSSet object. A keyed
// archive wraps lists in an object with an NS.objects field.
inline QList<int> entries(const BplNode &node, const Table &objects)
{
    const BplNode *list = deref(node, objects);
    if (!list)
        return {};
    if (list->kind == BplNode::Array || list->kind == BplNode::Set)
        return list->items;
    const BplNode *inner = field(*list, QStringLiteral("NS.objects"), objects);
    return inner && inner->kind == BplNode::Array ? inner->items : QList<int>();
}

// The archived class name behind a $class link.
inline QString clsOf(const BplNode &node, const Table &objects)
{
    const BplNode *meta = field(node, QStringLiteral("$class"), objects);
    if (!meta)
        return QString();
    const BplNode *name = field(*meta, QStringLiteral("$classname"), objects);
    return name ? bplText(*name, objects) : QString();
}

} // namespace Nib

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "NibNote.hpp"

#include "NibDict.hpp"
#include "NibTree.hpp"

namespace {

using Table = Nib::Table;
using Nib::clsOf;
using Nib::entries;
using Nib::field;

// Apple keyed archives number UIDs by position in $objects, not by table
// index; translate them once so every lookup can treat them as plain refs.
void translateUids(const BplNode &archive, Table &objects)
{
    const BplNode *objs = field(archive, QStringLiteral("$objects"), objects);
    if (!objs || (objs->kind != BplNode::Array && objs->kind != BplNode::Set))
        return;
    const qsizetype count = objs->items.size();
    for (BplNode &node : objects)
        if (node.kind == BplNode::Uid && node.num < static_cast<quint64>(count))
            node.num = objs->items.at(static_cast<int>(node.num));
}

// The IB.objectdata (or root) payload behind a keyed archive's $top.
const BplNode *objectData(const BplNode &archive, const Table &objects)
{
    // A keyed archive holds its payload under $top; some archives point there directly.
    const BplNode *top = field(archive, QStringLiteral("$top"), objects);
    if (!top)
        top = &archive;
    const BplNode *data = field(*top, QStringLiteral("IB.objectdata"), objects);
    return data ? data : field(*top, QStringLiteral("root"), objects);
}

// The file's owner line: the class behind NSRoot.
QString nibOwnerLine(const BplNode &data, const Table &objects)
{
    const BplNode *root = field(data, QStringLiteral("NSRoot"), objects);
    if (!root)
        return QString();
    const BplNode *name = field(*root, QStringLiteral("NSClassName"), objects);
    const BplNode *ib = field(*root, QStringLiteral("IBClassReference"), objects);
    const QString cls = clsOf(*root, objects);
    const QString label = name ? bplText(*name, objects) : (ib ? bplText(*ib, objects) : cls);
    return label.isEmpty() ? cls : cls + QLatin1Char(' ') + label;
}

// One outlet connector: "label → destination class".
void connectorLine(const BplNode &link, const Table &objects, QStringList *out)
{
    const BplNode *label = field(link, QStringLiteral("NSLabel"), objects);
    const BplNode *dest = field(link, QStringLiteral("NSDestination"), objects);
    const QString to = dest ? clsOf(*dest, objects) : QString();
    *out << QStringLiteral("  ") + (label ? bplText(*label, objects) : to) + QStringLiteral(" → ")
            + (to.isEmpty() ? QStringLiteral("object") : to);
}

} // namespace

void nibSummary(const BplNode &data, int count, const QList<BplNode> &objects, QStringList *out)
{
    *out << QStringLiteral("Interface Builder archive · ") + QString::number(count) + QStringLiteral(" objects");
    const QString owner = nibOwnerLine(data, objects);
    if (!owner.isEmpty())
        *out << QStringLiteral("root ") + owner;
}

// The outlet lines of one connection list; returns the binding count.
int connectorBindings(const BplNode &list, const Table &objects, QStringList *out)
{
    int bindings = 0;
    for (int index : entries(list, objects)) {
        const BplNode *link = Nib::ref(index, objects);
        if (!link)
            continue;
        const QString cls = clsOf(*link, objects);
        if (cls.contains(QLatin1String("Binding"))) {
            ++bindings;
            continue;
        }
        if (cls.contains(QLatin1String("Outlet")) || cls.contains(QLatin1String("Connector")))
            connectorLine(*link, objects, out);
    }
    return bindings;
}

void nibConnectLines(const BplNode &data, const QList<BplNode> &objects, QStringList *out)
{
    const BplNode *list = field(data, QStringLiteral("NSConnections"), objects);
    if (!list)
        return;
    const int bindings = connectorBindings(*list, objects, out);
    if (bindings > 0)
        *out << QStringLiteral("  bindings: ") + QString::number(bindings);
}

// The Interface Builder tree of a .nib keyedobjects archive as caption lines.
// Empty when the bytes are not a nib archive.
QString nibNote(const QByteArray &bytes)
{
    Table objects;
    int root = -1;
    if (!bplParse(bytes, &objects, &root) || root < 0 || root >= objects.size())
        return QString();
    const BplNode &archive = objects.at(root);
    translateUids(archive, objects);
    const BplNode *data = objectData(archive, objects);
    if (!data)
        return QString();
    QStringList out;
    nibSummary(*data, objects.size(), objects, &out);
    nibTreeBlock(*data, objects, &out);
    nibConnectLines(*data, objects, &out);
    return out.join(QLatin1Char('\n'));
}

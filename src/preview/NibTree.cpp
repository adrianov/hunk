// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "NibTree.hpp"

#include "NibDict.hpp"

namespace {

using Table = Nib::Table;
using Nib::clsOf;
using Nib::field;

// The printable label of one tree object: class, else "object", plus name.
QString labelOf(const BplNode &node, const QString &name, const Table &objects)
{
    const QString cls = clsOf(node, objects);
    const QString base = cls.isEmpty() ? QStringLiteral("object") : cls;
    return name.isEmpty() ? base : base + QLatin1Char(' ') + name;
}

// Names of the objects referenced by the parallel key/value lists.
QHash<int, QString> namePairs(const BplNode &keys, const BplNode &values, const Table &objects)
{
    QHash<int, QString> names;
    const QList<int> ks = Nib::entries(keys, objects);
    const QList<int> vs = Nib::entries(values, objects);
    for (int at = 0; at < ks.size() && at < vs.size(); ++at) {
        const QString name = bplText(objects.at(ks.at(at)), objects);
        if (!name.isEmpty())
            names.insert(vs.at(at), name);
    }
    return names;
}

// Windows hold their content view through a reverse link; record it unless
// the child already has a real superview.
void linkContent(QHash<int, int> &parent, const BplNode &node, int at, const Table &objects)
{
    const BplNode *content = field(node, QStringLiteral("NSWindowView"), objects);
    if (content && content->kind == BplNode::Uid && !parent.contains(static_cast<int>(content->num)))
        parent.insert(static_cast<int>(content->num), at);
}

} // namespace

QHash<int, QString> nibNames(const BplNode &data, const QList<BplNode> &objects)
{
    // Named objects: NSObjectsKeys and NSObjectsValues are parallel lists.
    const BplNode *keys = field(data, QStringLiteral("NSObjectsKeys"), objects);
    const BplNode *values = field(data, QStringLiteral("NSObjectsValues"), objects);
    if (!keys || !values)
        return {};
    return namePairs(*keys, *values, objects);
}

QHash<int, int> nibParents(const QList<BplNode> &objects)
{
    QHash<int, int> parent;
    for (int at = 0; at < objects.size(); ++at) {
        if (objects.at(at).kind == BplNode::Uid)
            continue; // UID aliases resolve to their target dict, already scanned
        // Views point up via NSSuperview; windows point down at their content view.
        const BplNode *superview = field(objects.at(at), QStringLiteral("NSSuperview"), objects);
        if (superview && superview->kind == BplNode::Uid)
            parent.insert(at, static_cast<int>(superview->num));
        else
            linkContent(parent, objects.at(at), at, objects);
    }
    return parent;
}

QList<int> nibTops(const QList<BplNode> &objects, const QHash<int, int> &parents)
{
    QList<int> tops;
    for (int at = 0; at < objects.size(); ++at) {
        if (objects.at(at).kind == BplNode::Uid)
            continue;
        const QString cls = clsOf(objects.at(at), objects);
        if ((cls.contains(QLatin1String("View")) || cls.contains(QLatin1String("Window"))) && !parents.contains(at))
            tops.append(at);
    }
    return tops;
}

void nibTreeLines(const QList<BplNode> &objects, const QHash<int, int> &parents, const QHash<int, QString> &names,
                  int start, const QString &indent, QStringList *out)
{
    if (out->size() > 18 || indent.size() > 30)
        return;
    *out << indent + labelOf(objects.at(start), names.value(start), objects);
    const QList<int> kids = parents.keys(start);
    for (int kid : kids)
        nibTreeLines(objects, parents, names, kid, indent + QLatin1String("  "), out);
}

void nibTreeBlock(const BplNode &data, const QList<BplNode> &objects, QStringList *out)
{
    const QHash<int, QString> names = nibNames(data, objects);
    const QHash<int, int> parents = nibParents(objects);
    const QList<int> tops = nibTops(objects, parents);
    for (int start : tops)
        nibTreeLines(objects, parents, names, start, QStringLiteral("  "), out);
}

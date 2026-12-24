// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "I18nYaml.hpp"

namespace {

struct Frame {
    int indent = 0;
    QString key;
};

// The first ':' that ends a mapping key: followed by a space or the end of the line.
int keyColon(const QString &content)
{
    for (int i = 0; i < content.size(); ++i) {
        if (content.at(i) != QLatin1Char(':'))
            continue;
        if (i + 1 == content.size() || content.at(i + 1) == QLatin1Char(' '))
            return i;
    }
    return -1;
}

// One mapping line: the key and its raw value; a false result skips the line.
bool entryParts(const QString &content, QString *key, QString *value)
{
    const int sep = keyColon(content);
    if (sep < 0)
        return false;
    *key = content.left(sep).trimmed();
    *value = content.mid(sep + 1).trimmed();
    return true;
}

// Mapping keys materialize as they are walked, so the first leaf under a fresh branch creates it.
I18nNode *descend(I18nNode &root, const QVector<Frame> &stack)
{
    I18nNode *node = &root;
    for (const Frame &frame : stack)
        node = &node->kids[frame.key];
    return node;
}

void setLeaf(I18nNode &root, const QVector<Frame> &stack, const QString &key, const QString &value, int line)
{
    I18nNode &leaf = descend(root, stack)->kids[key];
    leaf.value = value;
    leaf.line = line;
}

} // namespace

// Handles one mapping entry: a nested branch, a scalar, or a block; returns the consumed body lines.
static int parseEntry(I18nNode &root, QVector<Frame> &stack, const QStringList &lines, int ln, int indent,
                      const QString &content)
{
    QString key, value;
    if (!entryParts(content, &key, &value))
        return 0;
    if (isBlockHeader(value)) {
        int consumed = 0;
        setLeaf(root, stack, key, blockBody(lines, ln, indent, value.startsWith(QLatin1Char('>')), &consumed), ln);
        return consumed;
    }
    if (value.isEmpty()) {
        stack.append({indent, key});
        return 0;
    }
    setLeaf(root, stack, key, plainValue(value), ln);
    return 0;
}

I18nNode parseLocale(const QStringList &lines)
{
    I18nNode root;
    QVector<Frame> stack;
    int ln = 0;
    while (ln < lines.size()) {
        const int indent = indentOf(lines.at(ln));
        const QString content = lines.at(ln).trimmed();
        ++ln;
        if (content.isEmpty() || content.startsWith(QLatin1Char('#')))
            continue;
        while (!stack.isEmpty() && stack.last().indent >= indent)
            stack.removeLast();
        ln += parseEntry(root, stack, lines, ln, indent, content);
    }
    return root;
}

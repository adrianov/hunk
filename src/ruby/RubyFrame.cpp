// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

int closedEnd(const QStringList &lines, int start)
{
    const int indent = rubyIndent(lines.at(start - 1));
    for (int at = start + 1; at <= lines.size(); ++at) {
        if (rubyIndent(lines.at(at - 1)) <= indent && rubyEndLine(lines.at(at - 1)))
            return at;
    }
    return lines.size();
}

bool nextDeep(const QStringList &lines, int line)
{
    for (int at = line + 1; at <= lines.size(); ++at) {
        if (!lines.at(at - 1).trimmed().isEmpty())
            return rubyIndent(lines.at(at - 1)) > rubyIndent(lines.at(line - 1));
    }
    return false;
}

int topStart(const QStringList &lines, int at, bool *stop)
{
    if (rubyEndLine(lines.at(at - 1))) {
        *stop = true;
        return at < lines.size() ? at + 1 : 0;
    }
    *stop = nextDeep(lines, at);
    return *stop ? at : 0;
}

bool lineScope(const QStringList &lines, int at, const QString &text, int *hit)
{
    QString name;
    if (rubyDefName(text, &name)) {
        *hit = at;
        return true;
    }
    if (rubyTypeName(text, &name)) {
        *hit = 0;
        return true;
    }
    if (rubyIndent(text) != 0)
        return false;
    bool stop = false;
    *hit = topStart(lines, at, &stop);
    return stop;
}

} // namespace

int rubyScopeStart(const QStringList &lines, int line)
{
    int limit = rubyIndent(lines.at(line - 1));
    for (int at = line; at >= 1; --at) {
        const QString text = lines.at(at - 1);
        if (text.isEmpty() || rubyIndent(text) > limit)
            continue;
        limit = rubyIndent(text);
        int hit = 0;
        if (lineScope(lines, at, text, &hit))
            return hit;
    }
    return 1;
}

int rubyScopeLast(const QStringList &lines, int start)
{
    QString name;
    const QString &head = lines.at(start - 1);
    if (rubyDefName(head, &name))
        return rubyClosed(head) ? start : closedEnd(lines, start);
    return rubyClosed(head) ? lines.size() : closedEnd(lines, start);
}

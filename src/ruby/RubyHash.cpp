// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

int assignAt(const QStringList &lines, int line)
{
    for (int at = line; at >= 1; --at) {
        QString name;
        if (rubyAssign(lines.at(at - 1), &name) && rubySigEnd(lines, at) >= line && rubyHashValue(lines, at))
            return at;
    }
    return 0;
}

QString nestConst(const QString &owner, const QString &name)
{
    if (owner.isEmpty() || name.contains(QLatin1String("::")))
        return name;
    return owner + QStringLiteral("::") + name;
}

} // namespace

QString rubyHashOwner(const QStringList &lines, int line, const QString &name)
{
    if (line < 1 || line > lines.size() || name.isEmpty())
        return {};
    const int at = assignAt(lines, line);
    if (at <= 0)
        return {};
    for (const RubyHashKey &key : rubyHashKeys(lines, at)) {
        if (key.line != line || key.name != name)
            continue;
        QString host;
        rubyAssign(lines.at(at - 1), &host);
        return host;
    }
    return {};
}

bool rubyHashOn(const QStringList &lines, int line, const QString &name)
{
    return !rubyHashOwner(lines, line, name).isEmpty();
}

void noteRubyHash(const QStringList &lines, int line, const QString &path, const QString &owner,
                  QHash<QString, QList<LangDef>> *out)
{
    QString name;
    if (line < 1 || line > lines.size() || !rubyAssign(lines.at(line - 1), &name))
        return;
    const QString host = nestConst(owner, name);
    for (const RubyHashKey &key : rubyHashKeys(lines, line)) {
        LangDef def;
        def.path = path;
        def.line = key.line;
        def.owner = host;
        def.signature = key.text.trimmed();
        (*out)[key.name].append(def);
    }
}

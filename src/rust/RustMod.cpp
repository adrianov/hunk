// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

#include "RubyDetail.hpp"

#include <QDir>
#include <QFileInfo>

namespace {

QString firstFile(const QString &root, const QStringList &cands)
{
    for (const QString &cand : cands) {
        if (QFileInfo::exists(cand))
            return QDir(root).relativeFilePath(cand);
    }
    return {};
}

QString rsFile(const QString &dir, const QString &name)
{
    return QDir(dir).filePath(name + QStringLiteral(".rs"));
}

QString modFileOf(const QString &dir, const QString &name)
{
    return QDir(dir).filePath(name + QStringLiteral("/mod.rs"));
}

bool crateRoot(const QString &stem)
{
    return stem == QLatin1String("mod") || stem == QLatin1String("lib") || stem == QLatin1String("main");
}

QStringList modCands(const QString &dir, const QString &stem, const QString &name)
{
    const QString base = crateRoot(stem) ? dir : QDir(dir).filePath(stem);
    return {rsFile(base, name), modFileOf(base, name)};
}

QString modFile(const QString &root, const QString &from, const QString &name)
{
    const QFileInfo info(QDir(root).filePath(from));
    return firstFile(root, modCands(info.path(), info.completeBaseName(), name));
}

QString modName(const QString &signature)
{
    const int at = signature.lastIndexOf(QLatin1String("mod "));
    if (at < 0)
        return {};
    int next = at + 4;
    return rustIdent(signature, &next);
}

QString bodyOf(const QStringList &lines)
{
    QStringList body;
    for (int at = 1; at < lines.size() && at < 40; ++at)
        body.append(lines.at(at));
    return body.join(QLatin1Char('\n'));
}

bool fileMod(const LangDef &def)
{
    return def.signature.contains(QLatin1String("mod ")) && !def.signature.contains(QLatin1Char('{'))
        && def.body.isEmpty();
}

} // namespace

LangDef rustOpen(const QString &root, const LangDef &def)
{
    if (!def.found() || !fileMod(def))
        return def;
    const QString path = modFile(root, def.path, modName(def.signature));
    if (path.isEmpty())
        return def;
    const QStringList lines = linesFor(root, path);
    LangDef open = def;
    open.path = path;
    open.line = 1;
    open.signature = lines.isEmpty() ? def.signature : lines.constFirst().trimmed();
    open.body = bodyOf(lines);
    return open;
}

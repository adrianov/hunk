// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

// Admin collection_action / member_action lines, and the definition a form action opens.

#include "LangTune.hpp"
#include "RubyDetail.hpp"

namespace {

bool identName(const QString &name)
{
    QString word;
    int next = 0;
    return rubyWord(name, 0, &word, &next) && next == name.size();
}

bool actionDecl(const QString &signature)
{
    QString word;
    int next = 0;
    return rubyWord(signature, rubySkip(signature, 0), &word, &next) && rubyActionWord(word);
}

bool routedPath(const QString &path)
{
    return path.contains(QLatin1String("/controllers/")) || path.contains(QLatin1String("/admin/"))
        || path.endsWith(QLatin1String("_controller.rb")) || path.startsWith(QLatin1String("admin/"))
        || path.startsWith(QLatin1String("controllers/"));
}

QList<LangDef> keepHits(const QList<LangDef> &hits, bool routed)
{
    QList<LangDef> kept;
    for (const LangDef &def : hits) {
        if ((defSig(def) || actionDecl(def.signature)) && (!routed || routedPath(def.path)))
            kept.append(def);
    }
    return kept;
}

bool actionDeclLine(const QString &line, QString *name)
{
    QString word;
    int next = 0;
    RubyArg arg;
    if (!rubyWord(line, rubySkip(line, 0), &word, &next) || !rubyActionWord(word))
        return false;
    if (rubyTake(line, next, &arg) != RubyKind::Found || !identName(arg.name))
        return false;
    *name = arg.name;
    return true;
}

} // namespace

bool rubyActionWord(const QString &word)
{
    return word == QLatin1String("collection_action") || word == QLatin1String("member_action")
        || word == QLatin1String("page_action") || word == QLatin1String("batch_action");
}

void noteActions(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out)
{
    for (int line = 1; line <= lines.size(); ++line) {
        QString name;
        if (actionDeclLine(lines.at(line - 1), &name))
            (*out)[name].push_back(rubyAt(lines, line, path));
    }
}

LangDef rubyActionPick(const QList<LangDef> &hits, const QString &path)
{
    const QList<LangDef> routed = keepHits(hits, true);
    return langPick(routed.isEmpty() ? keepHits(hits, false) : routed, path);
}

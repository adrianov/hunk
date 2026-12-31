// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "JsNav.hpp"

#include "LangLex.hpp"
#include "LangTune.hpp"
#include "RubyDetail.hpp"
#include "SyntaxRule.hpp"

const LangTune *jsLayer();

namespace {

bool callableSig(const LangDef &def)
{
    const QString &sig = def.signature;
    return sig.contains(QLatin1String("=>")) || sig.contains(QLatin1String("function"))
        || (sig.contains(QLatin1Char('(')) && sig.contains(QLatin1Char('{')));
}

// A capitalized name prefers the class it names over same-named members.
bool classSig(const LangDef &def)
{
    return def.signature.startsWith(QLatin1String("class "));
}

// Uses live in JS files and in the script regions of HTML files.
bool jsPath(const QString &path)
{
    const Lang lang = langFor(path);
    return lang == Lang::Js || lang == Lang::Html;
}

QList<LangDef> ownedBy(const QList<LangDef> &hits, const QString &owner)
{
    QList<LangDef> owned;
    for (const LangDef &def : hits) {
        if (def.owner == owner)
            owned.append(def);
    }
    return owned;
}

LangDef jsChoose(const QList<LangDef> &hits, const LangSpot &spot)
{
    // A receiver keeps only the members owned by its name; the shared chooser
    // then narrows to what the call can open.
    QList<LangDef> pool = hits;
    if (!spot.receiver.isEmpty() && spot.receiver != QLatin1String("this")) {
        const QList<LangDef> owned = ownedBy(hits, spot.receiver);
        if (!owned.isEmpty())
            pool = owned;
    }
    return langChoose(pool, spot, jsLayer());
}

void noteJs(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out)
{
    jsWalk(lines, path, out);
}

// An attribute name sits between < and >; a script-region name never does.
QString htmlName(const QString &text, int start, int end, SynKind kind)
{
    Q_UNUSED(kind);
    // Only a real tag's `<tagname` suppresses: `a < b` in script code names b.
    const int tag = start > 0 ? text.lastIndexOf(QLatin1Char('<'), start - 1) : -1;
    if (tag >= 0 && text.at(tag + 1).isLetter() && text.indexOf(QLatin1Char('>'), tag) >= start)
        return {};
    return text.mid(start, end - start);
}

} // namespace

const LangTune *jsLayer()
{
    static const LangTune tune = {
        .lang = Lang::Js,
        .method = true,
        .variable = true,
        .type = true,
        .choose = jsChoose,
        .note = noteJs,
        .use = jsUsesNote,
        .edge = jsWordEdge,
        .path = jsPath,
        .callable = callableSig,
        .word = jsWord,
        .typeSig = classSig,
    };
    return &tune;
}

LangDef jsUse(const LangSpot &spot)
{
    return langUsePick(spot, jsLayer());
}

void jsUsesNote(const QStringList &lines, const QString &path, const QStringList &names,
                QHash<QString, QList<LangDef>> *uses)
{
    jsWalk(lines, path, nullptr, uses, &names);
}

// HTML hovers the same JS names from its script regions; attribute names,
// which color as types, never become lookups.
const LangTune *htmlLayer()
{
    static const LangTune tune = {
        .lang = Lang::Js,
        .method = true,
        .variable = true,
        .type = true,
        .name = htmlName,
        .choose = jsChoose,
        .note = noteJs,
        .use = jsUsesNote,
        .edge = jsWordEdge,
        .path = jsPath,
        .callable = callableSig,
        .word = jsWord,
        .typeSig = classSig,
    };
    return &tune;
}

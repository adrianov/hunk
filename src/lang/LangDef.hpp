// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QPointer>
#include <QString>

#include <functional>

class QObject;

// Where a hovered name is defined. Every language fills these fields.
// A language layer adds names, exclusions, and ranking. The index and the walk stay shared.
struct LangDef {
    QString path;
    int line = 0;
    QString comment;
    QString signature;
    QString body;
    QString owner;
    // Set when the worktree has no definition and this one comes from the previous revision.
    bool prior = false;
    // Set when a left-pane hover resolved this hit in the previous revision.
    bool old = false;
    // Set when the hit is a whole file, so the popup place label omits the line.
    bool whole = false;

    bool found() const { return line > 0 && !path.isEmpty(); }
};

// One scope frame on a walker's stack: 't' type body, 'f' func, 'g' var or
// const group, 's' other scope; js uses 'c' class, 'o' object.
struct LangFrame {
    char kind = 0;
    QString name;
    // The doc above a var or const group; its entries inherit it.
    QString comment;
};

// One name under the cursor. `line` is the source line, `column` the character on that line.
// `onDef` is set when the visible diff line declares that name (def, class, module, or attr_reader).
// `old` is set when the name is on the left pane.
struct LangSpot {
    QString root;
    QString path;
    int line = 0;
    int column = 0;
    QString name;
    QString receiver;
    bool onDef = false;
    bool old = false;
};

// Definition of the name at `spot`, or an empty result when that language has none.
LangDef lookupDef(const LangSpot &spot);
// A usage of the name when `spot` is its class, module, or def. Empty otherwise.
LangDef lookupUse(const LangSpot &spot);
// Another name to index before `lookupUse`, such as the class for `initialize`.
QString moreUse(const LangSpot &spot);
LangSpot defSpot(const QString &root, const QString &path, int line, int column, const QString &name,
                 const QString &receiver = {}, bool onDef = false, bool old = false);
// Remembers the project root. A new root clears every language cache. `done` runs on `watch`.
void warmLang(const QString &root, QPointer<QObject> watch = {}, std::function<void()> done = {});
// Drops every found name, so a definition added or moved since is found on the next hover.
void forgetLang();
// Revision used when the worktree has no definition of a hovered name. Empty skips that search.
void langBase(const QString &rev);
// Stores `rev` and drops found names, so the next hover reads that revision when it must.
void refreshLang(const QString &rev);
bool langReady(const QString &root, const QString &path);

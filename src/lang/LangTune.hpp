// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "LangDef.hpp"
#include "SyntaxRule.hpp"

#include <QByteArray>
#include <QHash>
#include <QStringList>

// One language on the shared index. Null hooks keep the common walk, pick, and hover.
struct LangTune {
    Lang lang = Lang::None;
    bool method = false;
    bool variable = false;
    bool type = false;
    bool keyword = false;
    QString (*name)(const QString &text, int start, int end, SynKind kind) = nullptr;
    QString (*seek)(const QString &root, const QString &path, int line, const QString &name, bool old) = nullptr;
    bool (*extra)(const LangSpot &spot, LangDef *out) = nullptr;
    LangDef (*choose)(const QList<LangDef> &hits, const LangSpot &spot) = nullptr;
    void (*note)(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out) = nullptr;
    void (*use)(const QStringList &lines, const QString &path, const QStringList &names,
                QHash<QString, QList<LangDef>> *out) = nullptr;
    void (*reset)(int ticket) = nullptr;
    // Adds the body of a method an endless definition only calls.
    LangDef (*open)(const QString &root, const LangDef &def) = nullptr;
    // Use picking: the layer's word edge, file predicate, and the classifier
    // of what a call can open. The shared machinery lives in LangUse.cpp.
    bool (*edge)(const QString &code, int start, int end) = nullptr;
    bool (*path)(const QString &path) = nullptr;
    bool (*callable)(const LangDef &def) = nullptr;
    // Hover choosing: the layer's word rule and the classifier of the type or
    // class a capitalized name prefers. The shared chooser lives in LangPick.cpp.
    bool (*word)(QChar ch) = nullptr;
    bool (*typeSig)(const LangDef &def) = nullptr;
};

// Narrows a hover pool to what the spot's call can open, then prefers the
// type or class a capitalized name names, then picks by folder proximity.
LangDef langChoose(const QList<LangDef> &hits, const LangSpot &spot, const LangTune *tune);

const LangTune *langTune(Lang lang);
bool tuneKind(const LangTune *tune, SynKind kind);
QString langSeek(const QString &root, const QString &path, int line, const QString &name, bool old = false);
void langReset(int ticket);
// Folder names the worktree grep, the fallback walk, and the previous-revision grep skip, at any depth.
const char *const *langSkipDirs();
bool langSkipDir(const QString &name);
// Stem of a predicate name such as active?; empty when `name` is not that form.
QString langPredStem(const QString &name);
// True when a definition in `path` counts for a lookup in `lang`: JS defs also
// live in the <script> regions of HTML files.
bool sameNavLang(Lang lang, const QString &path);

QList<LangDef> langHits(const QString &root, const QString &name, Lang lang);
QList<LangDef> langUses(const QString &root, const QString &name);
// True when `spot` is on the left pane and the previous revision still has that name.
bool langOldSpot(const LangSpot &spot);
void langEnsure(const QString &root, const QString &name);
// Result of queueing a name: already indexed, start a walk, or wait for the walk in flight.
enum class Seek { Done, Walk, Wait };
Seek langBeginSeek(const QString &root, const QString &name, int *ticket);
void langDrain(const QString &root, int ticket);
void waitSought(const QString &root, const QString &name, int ticket);
// Walks the previous revision for `name` when a left-pane hover first needs it.
void langEnsureOld(const QString &root, const QString &name);
// GUI hover queues index walks instead of waiting on git. `watch` is notified when a walk finishes.
void langAsync(QObject *watch);
// True while a queued name or a previous-revision walk is still being indexed.
bool langBusy();
// True while a previous-revision walk started from the GUI is still running.
bool langOldBusy();
// True when the caller is the GUI thread and hover walks stay in the background.
bool langGui();
// Tells the hover watch that a background walk finished.
void langReady();
bool langSought(const QString &root, const QString &name);
bool langOldSought(const QString &root, const QString &name);
// True when the worktree index is ready, and the previous-revision index too if `fromOld`.
bool langReadyFor(const QString &root, const QString &name, bool fromOld);
QString langRev();
int langTicket();
void langDropOld();
void langStoreOld(const QStringList &names, const QHash<QString, QList<LangDef>> &found,
                  const QHash<QString, QList<LangDef>> &uses, int ticket, const QString &rev);
QList<LangDef> langOldHits(const QString &root, const QString &name, Lang lang);
QList<LangDef> langOldUses(const QString &root, const QString &name);
QList<LangDef> langHitsFor(const LangSpot &spot, Lang lang);
QList<LangDef> langUsesFor(const LangSpot &spot);
bool langCached(const QString &root);
LangDef langPick(const QList<LangDef> &defs, const QString &path);

// Keeps the hits a `keep` classifier accepts.
QList<LangDef> langWhereSig(const QList<LangDef> &hits, bool (*keep)(const LangDef &));

// The hit that the hovered line declares, when there is one.
LangDef langDefHere(const QList<LangDef> &hits, const LangSpot &spot);

// Drops uses outside `keepPath`'s language and the def's own line.
QList<LangDef> langKeptUses(const QList<LangDef> &uses, const LangDef &def, bool (*keepPath)(const QString &));

// The word at the hovered column, called with ( after it.
int langNameStart(const QString &code, int column, bool (*word)(QChar));
int langNameEnd(const QString &code, int column, bool (*word)(QChar));
bool langWordCall(const QString &code, int column, const QString &name, bool (*word)(QChar));

// Narrows a pool to the defs a hovered call can open; `code` is the layer's
// blanked line at spot.line.
QList<LangDef> langCalledPool(const QList<LangDef> &pool, const LangSpot &spot, const QString &code,
                              bool (*word)(QChar), bool (*callable)(const LangDef &));

// Whether the code holds `name` as a whole word under the layer's edge rule.
bool langHasName(const QString &code, const QString &name, bool (*edge)(const QString &, int, int));

// Records a def when `out` and `name` are usable; one place for every layer.
void langPush(QHash<QString, QList<LangDef>> *out, const QString &path, const QString &name, int line,
              const QString &comment, const QString &signature, const QString &owner);

// Tracks the {} scope frames a blanked code line opens or closes from `from`.
void langBraces(QList<LangFrame> *stack, const QString &code, int from);

// Notes the uses of `names` on one walked line; `declared` skips the def line.
void langUseNote(const QString &path, QHash<QString, QList<LangDef>> *uses, const QStringList *names, int line,
                 const QString &code, const QString &trimmed, const QString &declared,
                 bool (*edge)(const QString &, int, int));

// The use a hovered def opens, through the layer's tune.
LangDef langUsePick(const LangSpot &spot, const LangTune *tune);
void langWalk(const QString &root, const QStringList &names, QHash<QString, QList<LangDef>> *out,
             QHash<QString, QList<LangDef>> *uses);
// Definitions from files whose names match a constant, before the repository grep finishes.
void langHint(const QString &root, const QStringList &names, QHash<QString, QList<LangDef>> *out);
void langKeepHint(const QString &root, const QHash<QString, QList<LangDef>> &found);
// Worktree files whose names match a constant, best path first.
QStringList langNameHits(const QString &root, const QStringList &names);
void langNotePaths(const QString &root, const QStringList &paths, const QStringList &names,
                   QHash<QString, QList<LangDef>> *out, QHash<QString, QList<LangDef>> *uses);
// Notes one file from the worktree, or from the previous revision when `old` is set.
void langNoteFile(const QString &root, const QString &path, bool old, const QStringList &names,
                  QHash<QString, QList<LangDef>> *out, QHash<QString, QList<LangDef>> *uses);
QList<LangDef> langHereHits(const LangSpot &spot, Lang lang);
QList<LangDef> langHereUses(const LangSpot &spot);
void langDropHere();
void langDropFiles();
// Names missing from the worktree, or a left-pane hover, read from `rev` (a commit, HEAD, or other tree-ish).
void langWalkRev(const QString &root, const QString &rev, const QStringList &names, QHash<QString, QList<LangDef>> *out,
                 QHash<QString, QList<LangDef>> *uses);
// File text at `rev` for each path that contains one of `names`.
QHash<QString, QString> revTexts(const QString &root, const QString &rev, const QStringList &names);
// Worktree paths that contain one of `names`. False when `root` or `names` is empty.
bool workHits(const QString &root, const QStringList &names, QStringList *paths);
// Worktree files whose text contains one of `needles`. `word` keeps a whole word. `fold` ignores case.
QStringList langFind(const QString &root, const QStringList &needles, bool word, bool fold);
// Same scan over the given worktree paths.
QStringList langFindFiles(const QString &root, const QStringList &files, const QStringList &needles, bool word, bool fold);
// Runs git in `root`. `input` is written to stdin when it is not empty. Returns the exit code, or -1 when git cannot start or finish.
int gitBytes(const QString &root, const QStringList &args, const QByteArray &input, QByteArray *out);
void langAddGrep(QStringList *args, const QString &name);
void langAddSkip(QStringList *args);
// Cached worktree paths, from git ls-files or a directory walk when git cannot list the root.
QStringList langTreeFiles(const QString &root);
// Same listing, including the hover skip folders. Dropped with the rest of the language cache.
QStringList langAllFiles(const QString &root);
// One file at `rev`, or empty when git cannot read it.
QString revText(const QString &root, const QString &rev, const QString &path);

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "LangDef.hpp"

#include <QHash>
#include <QList>
#include <QStringList>

// Pieces of the Rust hover layer. A call opens the function that has a body.
// A type, const, or module opens its definition. A local or parameter opens its binding.

struct RustItem {
    char kind = 0;
    QString name;
    QString owner;
};

struct RustFn {
    int from = 0;
    int to = 0;
    QString owner;
};

// Codes and function ranges for one hovered file, reused across extra and choose.
struct RustReady {
    QStringList lines;
    QStringList codes;
    QList<RustFn> funcs;
};

struct RustBind {
    int line = 0;
    int start = 0;
};

struct RustFrame {
    int depth = 0;
    char kind = 0;
    QString name;
    QString owner;
    QString key;
    int slot = -1;
    int from = 0;
    int braceLine = 0;
};

struct RustPend {
    bool on = false;
    char kind = 0;
    int line = 0;
    int nest = 0;
    int slot = -1;
    QString name;
    QString owner;
    QString signature;
};

struct RustNote {
    QList<RustFrame> stack;
    int depth = 0;
    RustPend pend;
    RustPend claim;
    QHash<QString, QList<LangDef>> *out = nullptr;
    QList<RustFn> *funcs = nullptr;
    QString path;
    const QStringList *lines = nullptr;
    const QStringList *codes = nullptr;
};

bool rustWord(QChar ch);
bool rustListed(const char *const *words, const QString &word);
QStringList rustCodes(const QStringList &lines);
QString rustComment(const QStringList &lines, int line);
int rustSkip(const QString &code, int at);
int rustAttr(const QString &code, int at);
QString rustIdent(const QString &code, int *at);
bool rustKw(const QString &code, int *at, const char *word);
bool rustScope(const QString &code, int at);
void rustNoteBind(QList<RustBind> *binds, int line, int start);
int rustNest(const QString &code, int nest);
int rustPair(const QString &code, int at, QChar open, QChar close);
int rustItemAt(const QString &code);
bool rustRawAt(const QString &line, int i, int *hashes, int *quote);
bool rustRawEnd(const QString &line, int i, int hashes);
bool rustLifetime(const QString &line, int i);

bool rustItem(const QString &code, RustItem *item);
QString rustImplOwner(const QString &code);
bool rustField(const QString &code, QString *name);
bool rustVariant(const QString &code, QString *name);
bool rustDone(char kind, const QString &code, int nest);

int rustPush(QHash<QString, QList<LangDef>> *out, const QString &path, const QString &name, int line,
             const QString &comment, const QString &signature, const QString &owner);
QString rustOwner(const QList<RustFrame> &stack);
bool rustInFn(const QList<RustFrame> &stack);
char rustTop(const QList<RustFrame> &stack);

bool rustOpens(char kind);
void rustPop(RustNote *note, int line);
void rustBraces(RustNote *note, int line, const QString &code);
void rustClaim(RustNote *note, int line, const QString &raw, const RustItem &item);
void rustStart(RustNote *note, int line, const QString &raw, const QString &code, const RustItem &item);
void rustFinish(RustNote *note, int line, const QString &raw, const QString &code);
void rustInline(RustNote *note, const QString &code, char kind, const QString &owner, int line, const QString &raw);
void rustWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out, QList<RustFn> *funcs);
QList<RustFn> rustFns(const QStringList &lines);
RustFn rustFnAt(const QList<RustFn> &funcs, int line);
RustReady rustReady(const QString &root, const QString &path);
void rustForget();
RustBind rustLocal(const QStringList &codes, const RustFn &fn, int line, int column, const QString &name, bool *onDecl);
QString rustBindType(const QStringList &codes, const RustBind &bind, const QString &name);
void rustParams(const QStringList &codes, const RustFn &fn, const QString &name, QList<RustBind> *binds);
QString rustAssigned(const QString &code, int start);
QString rustTyped(const QString &code, int at);

int rustWordAt(const QString &text, int column, QString *word);
bool rustCall(const QString &code, int column, const QString &name);
bool rustMacro(const QString &code, int column, const QString &name);
bool rustDotted(const QString &code, int column, const QString &name);
QString rustRecv(const QList<RustFn> &funcs, const QStringList &codes, const LangSpot &spot);
bool rustExtra(const LangSpot &spot, LangDef *out);
LangDef rustOpen(const QString &root, const LangDef &def);
void rustUses(const QStringList &lines, const QString &path, const QStringList &names,
              QHash<QString, QList<LangDef>> *out);
LangDef rustUse(const LangSpot &spot);

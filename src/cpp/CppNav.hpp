// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "LangDef.hpp"

#include <QHash>
#include <QList>
#include <QStringList>

// Pieces of the C++ hover layer. A call opens the function that has a body.
// A type or enumerator opens its definition. A local, parameter, or field opens its declaration.
// The definition opens a use.

struct CppSig {
    QString name;
    QString owner;
    int nameAt = -1;
};

struct CppFunc {
    int from = 0;
    int to = 0;
    QString owner;
};

struct CppBind {
    int line = 0;
    int start = 0;
};

struct CppFrame {
    int depth = 0;
    char kind = 0;
    QString name;
    QString owner;
    QString key;
    int slot = -1;
    int from = 0;
    int braceLine = 0;
    QString signature;
    QString comment;
};

struct CppClaim {
    char kind = 0;
    QString name;
    QString owner;
    QString key;
    int slot = -1;
    int from = 0;
    QString signature;
    QString comment;
};

struct CppPending {
    bool on = false;
    bool params = false;
    int parens = 0;
    int line = 0;
    QString name;
    QString owner;
    QString signature;
    QString comment;
};

struct CppNote {
    QList<CppFrame> stack;
    int depth = 0;
    bool block = false;
    CppPending pend;
    CppClaim claim;
    CppClaim held;
    QHash<QString, QList<LangDef>> *out = nullptr;
    QList<CppFunc> *funcs = nullptr;
    QString path;
    const QStringList *lines = nullptr;
};

bool cppWord(QChar ch);
bool cppListed(const char *const *words, const QString &word);
const char *const *cppStmt();
const char *const *cppSpec();
QString cppBefore(const QString &text, int at, int *start);
QStringList cppWords(const QString &text, int from, int to);
// The line with literals and /* */ comment text blanked and the // comment
// cut; `block` carries an open comment across lines when the caller walks.
QString cppCode(const QString &line, bool *block = nullptr);
bool cppLead(const QString &trimmed);
bool cppAllowed(const QString &prefix);
bool cppTyped(const QString &prefix);

bool cppFuncDecl(const QString &code, CppSig *sig);
bool cppVarDecl(const QString &code, QString *name, int *at);
bool cppTypeDecl(const QString &code, QString *name, char *kind);
bool cppOpens(const QStringList &lines, int line, const QString &code, bool block);
QString cppComment(const QStringList &lines, int line);
int cppParens(const QString &code);
bool cppTrailer(const QString &trimmed);
bool cppNamespace(const QString &code);

int cppPush(QHash<QString, QList<LangDef>> *out, const QString &path, const QString &name, int line,
            const QString &comment, const QString &signature, const QString &owner);
void cppIdents(const QString &part, const QString &owner, int line, const QString &header, const QString &path,
               QHash<QString, QList<LangDef>> *out);
QString cppClass(const QList<CppFrame> &stack);
bool cppInFunc(const QList<CppFrame> &stack);
bool cppMember(const QList<CppFrame> &stack, int depth);

bool cppFeed(CppNote *note, int line, const QString &raw, const QString &code, const QString &trimmed, bool *again);
void cppFresh(CppNote *note, int line, const QString &raw, const QString &code, bool *again);
void cppBraces(CppNote *note, int line, const QString &code);
void cppFlush(CppNote *note);
void cppWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out, QList<CppFunc> *funcs);

QList<CppFunc> cppFuncs(const QStringList &lines);
CppFunc cppFuncAt(const QList<CppFunc> &funcs, int line);
bool cppDeclAt(const QString &code, int at, const QString &name);
CppBind cppLocal(const QStringList &lines, const CppFunc &fn, int line, int column, const QString &name, bool *onDecl);
QString cppTypeBefore(const QString &code, int nameAt);

int cppWordAt(const QString &text, int column, QString *word);
bool cppCall(const QString &code, int column, const QString &name);
bool cppDotted(const QString &code, int column, const QString &name);
QString cppRecv(const QStringList &lines, const LangSpot &spot);
bool cppExtra(const LangSpot &spot, LangDef *out);
void cppUses(const QStringList &lines, const QString &path, const QStringList &names,
             QHash<QString, QList<LangDef>> *out);
LangDef cppUse(const LangSpot &spot);
QString cppIncPath(const QString &line);
LangDef cppIncAt(const QStringList &lines, const QString &path, const QString &name, int skip);
QString cppHeadPath(const QString &root, const QString &from, const QString &inc);
QString cppPairPath(const QString &root, const QString &path);
LangDef cppFollowInc(const QString &root, const QString &start, const QString &name);
bool cppIncSelf(const LangSpot &spot, LangDef *out);
LangDef cppInclude(const LangSpot &spot);
void cppHeadReset(int ticket);

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "LangDef.hpp"

#include <QHash>
#include <QList>
#include <QStringList>

int rubySkip(const QString &line, int at);
bool rubyWordChar(QChar ch);
int rubyWordEnd(const QString &text, int at);
bool rubyWordHit(const QString &line, int at, const QString &name);
// Word hit that is not a longer method such as name? / name!.
bool rubyNameHit(const QString &line, int at, const QString &name);
// Column of `name` when the pointer sits on it or the first whole-word hit, else -1.
int rubyNameAt(const QString &line, int column, const QString &name);
bool rubyEndLine(const QString &line);
int rubyIndent(const QString &line);
bool rubyWord(const QString &line, int at, QString *word, int *next);
// True when `name` is one Ruby word and nothing else.
bool rubyIdentName(const QString &name);
QString rubyReceiver(const QString &text, int start);
QString rubyNewRecv(const QString &root, const QString &path, int line, int column, const QString &text,
                    bool old = false);
QString rubyNewAt(const QStringList &lines, int line, const QString &text, int end);
bool rubyCiteFit(const QString &root, const LangDef &use, const QString &name, const QString &owner);
LangDef rubyBuiltCall(const QList<LangDef> &hits, const LangSpot &spot);
bool rubyOwns(const QString &owner, const QString &name);
void rubyNoteBuilt(const QString &text, QStringList *types, QStringList *calls);
void rubyFactory(const QString &root, const QString &text, QStringList *types);
QString rubyLead(const LangSpot &spot, const QString &line = {});
QString rubyTyped(const LangSpot &spot, const QString &line);
// Model a relation chain returns. The text may include a leading assignment.
QString rubyOwnedExpr(const LangSpot &spot, const QString &expr);
// map(&:name) calls name on each element. The model that relation returns.
QString rubyProcType(const LangSpot &spot, const QString &line);

// One read of the hovered file and the method that encloses that line.
struct RubyBound {
    QStringList lines;
    int opened = 0;
    int last = 0;
};

QStringList readLines(const QString &root, const QString &path);
int defLine(const QStringList &lines, int line);
int methodLast(const QStringList &lines, int opened);
bool defSig(const LangDef &def);
QString constBefore(const QString &text, int dot);
bool keepOwner(QString *found, const QString &owner);
bool plainName(const QString &name);
RubyBound rubyBound(const LangSpot &spot);
QString methodType(const QString &root, const QString &name);
// Class a local in this method was assigned from, when that assignment returns one.
QString rubyLocalType(const LangSpot &spot, const RubyBound &bound);
// Class a plain receiver name stands for: that assignment, or the method it follows.
QString rubyNameType(const LangSpot &spot, const QString &name);
bool finderWord(const QString &word);
QString wordAt(const QString &text, int at);
QString followText(const QString &root, const QString &text, const QString &nest, const QString &method);
QString rubyFollow(const LangSpot &spot, const RubyBound &bound);
QStringList linesFor(const QString &root, const QString &path);
// Worktree lines, or the previous revision when `old` is set.
QStringList linesFor(const QString &root, const QString &path, bool old);
QStringList linesFor(const LangSpot &spot);
void rubyForgetLines();
LangDef rubyChain(const QList<LangDef> &hits, const LangSpot &spot);
// An endless method that only calls another method also shows that method.
LangDef rubyForward(const QString &root, const LangDef &def);
LangDef rubyViewPick(const QList<LangDef> &hits, const QString &path);
bool rubyDefName(const QString &line, QString *name);
QString rubyConst(const QString &text, int start, int end);
QString rubyParentName(const QString &line);
bool rubyTypeName(const QString &line, QString *name);
bool rubyAssign(const QString &line, QString *name);
// Drops the body of the last `name` constant and files it under each scope of `owner`:
// in `A::B`, also as `A::B::NAME` and `B::NAME`.
void rubyConstDef(const QString &owner, const QString &name, QHash<QString, QList<LangDef>> *out);
QStringList rubyLines(const QString &text);
QString rubyComment(const QStringList &lines, int line);
int rubySigEnd(const QStringList &lines, int line);
// Last line of a use that opens nesting on `line`, or `line` when that line is complete.
int rubyUseEnd(const QStringList &lines, int line);
QString rubyJoin(const QStringList &lines, int first, int last);
// Whole case around a `case` or `when` line, or empty when that line is neither.
QString rubyCaseText(const QStringList &lines, int line);
// Popup text for a use: the whole case when that use sits on a `when` line.
LangDef rubyShownUse(LangDef use);
LangDef rubyAt(const QStringList &lines, int line, const QString &path);
bool rubyClosed(const QString &line);
bool rubyBlockOpen(const QString &signature);
// Assignment whose RHS opens if/unless/case/begin or a do/{ block — needs the body through end.
bool rubyAssignOpen(const QString &signature);
bool rubySpecPath(const QString &path);
bool rubyDsl(const QString &line, QString *name);
// Boolean field :name or attribute :name also defines name?.
void rubyNoteBoolPred(const QString &name, const QString &text, QHash<QString, QList<LangDef>> *out);
// define_method :name, :name?, a quoted name, or a name built in an each over a word list.
bool rubyNoteDefine(const QStringList &lines, int line, const QString &path, const QString &owner,
                    QHash<QString, QList<LangDef>> *out);
QString rubyInflect(const QString &word, const QString &how);
QStringList rubyEachWords(const QStringList &lines, int line, QString *var);
// class_name: 'User' under the column, or empty.
QString rubyClassQuote(const QString &text, int column);
// Quoted `action: 'create'` under the column, when that line is a form or URL helper.
QString rubyActionQuote(const QString &root, const QString &path, int line, int column, const QString &text,
                        bool old = false);
bool rubyActionWord(const QString &word);
void noteActions(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out);
LangDef rubyActionPick(const QList<LangDef> &hits, const QString &path);
bool rubyActionExtra(const LangSpot &spot, LangDef *out);
// belongs_to :user under the column opens User. `signature` is the continued declaration.
QString rubyAssocClass(const QString &text, int column, const QString &name, const QString &signature = {});
// belongs_to :user is User, has_many :orders is Order, unless class_name says otherwise.
QString rubyAssocType(const QString &text, const QString &name);
// enum :status, { finished: 3 } indexes each value on that class.
void noteRubyEnum(const QStringList &lines, int line, const QString &path, const QString &owner,
                  QHash<QString, QList<LangDef>> *out);
// A top-level key of a constant hash: its word, line, and the source line it sits on.
struct RubyHashKey {
    QString name;
    int line = 0;
    QString text;
};
// Whether the assignment on `line` continues into a `{ ... }` hash literal.
bool rubyHashValue(const QStringList &lines, int line);
// Top-level keys of the constant hash assigned on `line`, empty when it is not a hash.
QList<RubyHashKey> rubyHashKeys(const QStringList &lines, int line);
// Constant hash: CONST = { key: value } indexes each top-level key on that constant.
void noteRubyHash(const QStringList &lines, int line, const QString &path, const QString &owner,
                  QHash<QString, QList<LangDef>> *out);
// Constant that owns this hash key, or empty.
QString rubyHashOwner(const QStringList &lines, int line, const QString &name);
bool rubyHashOn(const QStringList &lines, int line, const QString &name);
// Ordinary `key: value` stays quiet. A constant-hash read such as CONST[:key] or CONST.fetch(:key).
bool rubyHashQuiet(const LangSpot &spot);
bool rubyHashRead(const LangSpot &spot);
bool rubyHashReadAt(const QString &line, int at);
LangDef rubyHashPick(const QList<LangDef> &hits, const LangSpot &spot);
bool rubyHashMine(const LangSpot &spot, const LangDef &def);
QList<LangDef> rubyHashCalls(const QList<LangDef> &uses, const QString &name);
LangDef rubyHashUse(const LangSpot &spot, const LangDef &mine, const QList<LangDef> &uses);
bool rubyHashUseLine(const QString &line, const QString &name);
// Use of a constant-hash key, or empty when this cite is an ordinary call.
LangDef rubyHashCite(const LangSpot &spot, const LangDef &mine, const QList<LangDef> &uses);
bool rubyHashExtra(const LangSpot &spot, LangDef *out);
// where(...).finished inside an included module is that enum value on the including class.
QString rubyEnumHost(const LangSpot &spot, const QString &line);
// A scope such as active, or a query such as where, returns the model of the call before it.
bool rubyKeeps(const QString &root, const QString &word);
// validate :name / before_action :name — a cite of that method for Command-click from its def.
bool rubyCallbackUse(const QString &line, const QString &name);
// Named groups: include_context opens shared_context; Grape use :group opens params :group.
struct RubyArg {
    QString word;
    QString name;
    int call = 0;
    int line = 0;
    int start = 0;
    int end = 0;
};

enum class RubyKind { None, Wait, Found };

// Shared call+argument walk for include_context and Grape use (lookahead window and ownership).
constexpr int kRubyArgLook = 8;
bool rubyReadFirst(const QStringList &lines, int call, int at, RubyArg *group);
bool rubyArgOwns(const RubyArg &group, int line, int at);
QString rubySymAt(const QList<RubyArg> &syms, int line, int column, const QString &name = {});

bool rubyHead(const QString &line, QString *word, int *next);
bool rubySharedWord(const QString &word);
bool rubyParamsWord(const QString &word);
bool rubyUseWord(const QString &word);
RubyKind rubyTake(const QString &text, int at, RubyArg *arg);
bool rubySharedStart(const QString &line);
bool rubyShared(const QString &text, QString *name);
bool rubyParamsStart(const QString &line);
bool rubyParams(const QString &text, QString *name);
bool rubyNamedStart(const QString &signature);
bool rubyLetStart(const QString &line);
bool rubyLet(const QString &text, QString *name);
void noteLetGroups(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out);
bool rubyLetExtra(const LangSpot &spot, LangDef *out);
QString rubyDescribeSeek(const QString &root, const QString &path, int line, const QString &name, bool old = false);
bool rubyDescribeExtra(const LangSpot &spot, LangDef *out);
QString rubyUseKey(const LangSpot &spot, const QStringList &lines);
QString rubyUseArgName(const QStringList &lines, int line, int column);
QString rubyUseSought(const QStringList &lines, int line);
void noteParamsGroups(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out);
bool rubyHelpersMix(const QString &line, QString *name);
QString rubyHelpersSeek(const QString &root, const QString &path, int line, const QString &name, bool old = false);
bool rubyHelpersExtra(const LangSpot &spot, LangDef *out);
QString rubyGrapeSeek(const QString &root, const QString &path, int line, const QString &name, bool old = false);
bool rubyGrapeExtra(const LangSpot &spot, LangDef *out);
bool rubyOnWord(const QString &line, int column, const QString &word);
QStringList rubyFileLines(const QString &root, const QString &path, int line, bool old = false);
bool rubyIncludeWord(const QString &word);
QString rubyGroupName(const QString &root, const QString &path, int line, int column, bool old = false);
QString rubyGroupSeek(const QString &root, const QString &path, int line, const QString &name, bool old = false);
bool rubyGroupExtra(const LangSpot &spot, LangDef *out);
LangDef rubyGroupChoose(const QList<LangDef> &hits, const LangSpot &spot);
// True when this line declares that name as a def, class, module, or attr_reader / attr_accessor.
bool rubyLineDeclares(const QString &text, const QString &name);
bool rubyDeclared(const LangSpot &spot);
void rubyGroupNote(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out);
void rubyWrap(LangDef *def, const QStringList &opens);
void noteRuby(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out);
void rubyUses(const QStringList &lines, const QString &path, const QStringList &names,
              QHash<QString, QList<LangDef>> *out);
bool rubyForeignCall(const QString &line, const QString &name, const QString &owner);
void readSchemas(const QString &root, QHash<QString, LangDef> *out);
void schemaBump(int ticket);
void schemaStore(int ticket, const QString &root, QHash<QString, LangDef> columns);
QString rubyPlural(const QString &name);
QString modelTable(const QString &path);
QString lineAt(const QString &root, const QString &path, int line, bool old = false);
LangDef bestColumn(const QList<LangDef> &hits, const QString &model, const QString &line);
LangDef schemaFind(const QString &root, const QString &receiver, const QString &column, const QString &path, int line,
                   bool old = false);
bool rubyMixin(const QString &line, QString *name);
bool rubyCallMix(const QString &line, QString *module, QString *host);
QStringList rubyMixed(const QString &tail);
// Method on the class a snake_case receiver names, or on a module that class includes.
LangDef rubyLooseDef(const QList<LangDef> &hits, const LangSpot &spot);
// Class::CONST from a module that class includes, or empty.
LangDef rubyMixedConst(const LangSpot &spot);
void rubyAddHost(const QString &module, const QString &host);
void rubyResetMix();
QStringList rubyHosts(const QString &module);
// Best use of a sole concern method through include/prepend hosts, or empty.
LangDef rubyMixUse(const QString &root, const QList<LangDef> &uses, const LangDef &def, const QString &name);
// Bare call in a mixed-in module that also defines this method (Cache::Base#cache_params).
bool rubyHookUse(const QString &root, const LangDef &use, const LangDef &def, const QString &name);
bool rubyAssigned(const QString &line, const QString &name);
// An attr_reader or attr_accessor symbol is a method. Hovering it opens a call, not this line
// and not `@name =`, including when the diff line and the worktree line disagree.
// List is every symbol on that line. Note indexes each one outside a method, including a
// later line of the same reader. Reader means this visible line declares the name. On means
// this line of the file declares the name, including a continuation. Sig means a stored
// signature is that reader line.
bool rubyAttrReader(const QString &line, const QString &name);
bool rubyAttrOn(const QStringList &lines, int line, const QString &name);
QStringList rubyAttrList(const QString &line);
bool rubyNoteAttrs(const QStringList &lines, int line, const QString &path, const QString &text, const QString &owner,
                   bool method, QHash<QString, QList<LangDef>> *out);
bool rubyAttrSig(const QString &signature);
// `@name =` assignment, not a class variable.
bool rubyIvarAssigned(const QString &line, const QString &name);
bool rubyBlockArg(const QString &line, const QString &name);
bool rubyBareName(const QString &line, const QString &name);
// Line of this method parameter, or 0.
int rubyParamAt(const QStringList &lines, int defLine, const QString &name);
// Enclosing method, or the top-level block when that line has no method or class.
int rubyScopeStart(const QStringList &lines, int line);
int rubyScopeLast(const QStringList &lines, int start);
// Method-local assignment, method parameter, or block parameter for this bare name, else 0.
int rubyLocalLine(const LangSpot &spot);
// Spot is on that local's assignment, method parameter, or block parameter: bind line, else 0.
int rubyLocalBind(const LangSpot &spot);
int rubyMethodLastAt(const LangSpot &spot);
// Bare attr_reader / attr_accessor use, including a name before a dot, → `@name =` in that class.
// A symbol on a later line of that reader is the declaration, not a use.
bool rubyReaderExtra(const LangSpot &spot, LangDef *out);
// From a local's assignment, method parameter, or block parameter, the first later use in that method.
LangDef rubyLocalUse(const LangSpot &spot);
QString rubyMethodAt(const QString &root, const QString &path, int line, bool old = false);
LangDef joined(QList<LangDef> hits);
LangDef ancestorDef(const QString &root, const QString &parent, const QList<LangDef> &hits, const QString &path, int defLine);
QList<LangDef> hostDefs(const QString &root, const QString &module, const QList<LangDef> &hits, const QString &path, int defLine);
LangDef rubySuper(const LangSpot &spot);

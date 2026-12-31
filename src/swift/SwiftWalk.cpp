// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SwiftNav.hpp"

#include "CppNav.hpp"
#include "LangTune.hpp"

namespace {

// The frame stack of a walked file with the definition still pending its body.
struct SwiftNote {
    QList<SwiftFrame> stack;
    bool block = false;
    char kind = 0;
    QString name;
    int line = 0;
    QString sig;
    QString comment;
    QHash<QString, QList<LangDef>> *out = nullptr;
    QString path;
    const QStringList *lines = nullptr;
};

QString swiftOwner(const SwiftNote *note)
{
    for (int at = note->stack.size() - 1; at >= 0; --at) {
        if (note->stack.at(at).kind == 't')
            return note->stack.at(at).name;
    }
    return QString();
}

// A let or var is a stored property or global only outside functions and closures.
bool insideScope(const SwiftNote *note)
{
    for (const SwiftFrame &frame : note->stack) {
        if (frame.kind != 't')
            return true;
    }
    return false;
}

int parens(const QString &code)
{
    return code.count(QLatin1Char('(')) - code.count(QLatin1Char(')'));
}

void countBraces(const QString &code, int from, QList<SwiftFrame> *stack)
{
    for (int at = from; at < code.size(); ++at) {
        if (code.at(at) == QLatin1Char('{'))
            stack->append({'c', QString()});
        else if (code.at(at) == QLatin1Char('}') && !stack->isEmpty())
            stack->removeLast();
    }
}

void swiftRecord(SwiftNote *note, int line, const QString &trimmed, const QString &name)
{
    swiftPush(note->out, note->path, name, line, swiftComment(*note->lines, line), trimmed, swiftOwner(note));
}

void swiftProp(SwiftNote *note, int line, const QString &code, const QString &name, const QString &trimmed)
{
    if (!insideScope(note))
        swiftRecord(note, line, trimmed, name);
    countBraces(code, 0, &note->stack);
}

void swiftHold(SwiftNote *note, int line, const QString &code, const QString &trimmed, char kind, const QString &name)
{
    note->kind = kind;
    note->name = name;
    note->line = line;
    note->sig = trimmed;
    note->comment = swiftComment(*note->lines, line);
    countBraces(code, 0, &note->stack);
}

// A pending signature ends on the line that opens the body; the note keeps the
// declaration's line.
void swiftFinish(SwiftNote *note, const QString &code, const QString &trimmed)
{
    note->sig += note->sig.isEmpty() ? trimmed : QLatin1Char(' ') + trimmed;
    const int open = code.indexOf(QLatin1Char('{'));
    if (open < 0) {
        countBraces(code, 0, &note->stack);
        return;
    }
    const QString owner = swiftOwner(note);
    note->stack.append({note->kind, note->name});
    swiftPush(note->out, note->path, note->name, note->line, note->comment, note->sig, owner);
    note->kind = 0;
    countBraces(code, open + 1, &note->stack);
}

// Skips a /* */ block and returns whether the line holds no code.
bool swiftBlock(SwiftNote *note, const QString &trimmed)
{
    if (note->block) {
        const int end = trimmed.indexOf(QLatin1String("*/"));
        if (end < 0)
            return true;
        note->block = false;
        return trimmed.mid(end + 2).trimmed().isEmpty();
    }
    if (trimmed.startsWith(QLatin1String("/*"))) {
        note->block = trimmed.indexOf(QLatin1String("*/")) < 0;
        return true;
    }
    return false;
}

void swiftFresh(SwiftNote *note, int line, const QString &code, const QString &trimmed)
{
    char kind = 0;
    const QString name = swiftDeclName(code, &kind);
    if (name.isEmpty()) {
        countBraces(code, 0, &note->stack);
        return;
    }
    const int open = code.indexOf(QLatin1Char('{'));
    if (kind == 'p') {
        swiftProp(note, line, code, name, trimmed);
        return;
    }
    if (open >= 0) {
        swiftRecord(note, line, trimmed, name);
        note->stack.append({kind, name});
        countBraces(code, open + 1, &note->stack);
        return;
    }
    if (kind == 'f' && parens(code) == 0)
        swiftRecord(note, line, trimmed, name); // a protocol method or a predeclared function
    else
        swiftHold(note, line, code, trimmed, kind, name);
}

void swiftRead(SwiftNote *note, int line)
{
    const QString raw = note->lines->at(line - 1);
    const QString trimmed = raw.trimmed();
    if (swiftBlock(note, trimmed))
        return;
    const QString code = cppCode(raw);
    if (note->kind != 0)
        swiftFinish(note, code, trimmed);
    else
        swiftFresh(note, line, code, trimmed);
}

} // namespace

bool swiftWord(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_');
}

QString swiftComment(const QStringList &lines, int line)
{
    QStringList doc;
    for (int at = line - 2; at >= 0; --at) {
        const QString trimmed = lines.at(at).trimmed();
        if (!trimmed.startsWith(QLatin1String("///")))
            break;
        doc.prepend(trimmed.mid(3).trimmed());
    }
    return doc.join(QLatin1Char(' '));
}

void swiftPush(QHash<QString, QList<LangDef>> *out, const QString &path, const QString &name, int line,
               const QString &comment, const QString &signature, const QString &owner)
{
    if (!out || name.isEmpty())
        return;
    LangDef def;
    def.path = path;
    def.line = line;
    def.comment = comment;
    def.signature = signature;
    def.owner = owner;
    (*out)[name].append(def);
}

void swiftWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out)
{
    SwiftNote note;
    note.out = out;
    note.path = path;
    note.lines = &lines;
    for (int line = 1; line <= lines.size(); ++line)
        swiftRead(&note, line);
}

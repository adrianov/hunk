// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

// The Python definition walk. Indentation frames a file: a class or a def
// opens a frame, and the first code line at or above its indent closes it.
// A def whose signature spans lines holds until its parens close. Comments,
// blank lines, and string bodies never close a frame or declare a name.

#include "LangTune.hpp"
#include "PyNav.hpp"

namespace {

struct PyFrame {
    char kind; // 't' class, 'f' def
    QString name;
    int indent;
};

struct PyNote {
    const QStringList *lines = nullptr;
    QString path;
    QHash<QString, QList<LangDef>> *out = nullptr;
    QList<PyFrame> stack;
    PyText text;
    // A def or class whose signature spans lines, pending its closing paren.
    char kind = 0;
    QString name;
    int line = 0;
    int depth = 0;
    QString sig;
    QString comment;
    QString owner;
};

int indentOf(const QString &raw)
{
    int at = 0;
    while (at < raw.size() && raw.at(at).isSpace())
        ++at;
    return at;
}

QString ownerOf(const QList<PyFrame> &stack)
{
    for (const PyFrame &frame : stack) {
        if (frame.kind == 't')
            return frame.name;
    }
    return {};
}

bool inFunction(const QList<PyFrame> &stack)
{
    for (const PyFrame &frame : stack) {
        if (frame.kind == 'f')
            return true;
    }
    return false;
}

int parens(const QString &code)
{
    return code.count(QLatin1Char('(')) - code.count(QLatin1Char(')'));
}

void pyPop(QList<PyFrame> *stack, int indent)
{
    while (!stack->isEmpty() && indent <= stack->constLast().indent)
        stack->removeLast();
}

void pyRecord(PyNote *note)
{
    if (note->kind == 0)
        return;
    langPush(note->out, note->path, note->name, note->line, note->comment, note->sig, note->owner);
    note->kind = 0;
}

// A pending signature ends when its parens close; the balance carries across
// the lines of the signature. The docstring sits below the last signature
// line, so the comment re-anchors there; the "#" fallback above keeps reading
// from the def line itself.
void pyAppend(PyNote *note, int line, const QString &code, const QString &trimmed)
{
    note->sig += note->sig.isEmpty() ? trimmed : QLatin1Char(' ') + trimmed;
    note->depth += parens(code);
    if (note->depth > 0)
        return;
    note->comment = pyComment(*note->lines, line, note->line);
    pyRecord(note);
}

// A module constant or a class attribute; a function local never indexes.
void pyAssign(PyNote *note, int line, const QString &code, const QString &trimmed, const QString &owner)
{
    const QString assign = pyAssignName(code);
    if (assign.isEmpty() || inFunction(note->stack))
        return;
    langPush(note->out, note->path, assign, line, pyComment(*note->lines, line, line), trimmed, owner);
}

void pyFresh(PyNote *note, int line, int indent, const QString &code, const QString &trimmed)
{
    const QString owner = ownerOf(note->stack);
    char kind = 0;
    const QString name = pyDeclName(code, &kind);
    if (name.isEmpty()) {
        pyAssign(note, line, code, trimmed, owner);
        return;
    }
    if (parens(code) > 0) {
        note->kind = kind;
        note->name = name;
        note->line = line;
        note->depth = parens(code);
        note->sig = trimmed;
        note->owner = owner;
    } else {
        langPush(note->out, note->path, name, line, pyComment(*note->lines, line, line), trimmed, owner);
    }
    note->stack.append({kind, name, indent});
}

void pyRead(PyNote *note, int line)
{
    const QString raw = note->lines->at(line - 1);
    const QString code = pyCode(raw, &note->text);
    if (code.trimmed().isEmpty())
        return;
    if (note->kind != 0) {
        pyAppend(note, line, code, raw.trimmed());
        return;
    }
    const int indent = indentOf(raw);
    pyPop(&note->stack, indent);
    pyFresh(note, line, indent, code, raw.trimmed());
}

} // namespace

void pyWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out)
{
    PyNote note;
    note.lines = &lines;
    note.path = path;
    note.out = out;
    for (int line = 1; line <= lines.size(); ++line)
        pyRead(&note, line);
}

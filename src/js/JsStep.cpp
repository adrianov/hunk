// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "JsNav.hpp"

#include "LangLex.hpp"
#include "LangTune.hpp"

#include "SyntaxRule.hpp"

namespace {

const LangFrame jsTop(const QList<LangFrame> &stack)
{
    return stack.isEmpty() ? LangFrame() : stack.constLast();
}

// The class or object a def sits in: the nearest named frame.
QString jsOwner(const QList<LangFrame> &stack)
{
    for (int at = stack.size() - 1; at >= 0; --at) {
        const char kind = stack.at(at).kind;
        if (kind == 'c' || kind == 'o')
            return stack.at(at).name;
    }
    return {};
}

// The code between = and the brace names an arrow or function, not an object.
bool jsArrowHead(const QStringView &head)
{
    return head.contains(QLatin1String("=>")) || head.contains(QLatin1String("function"));
}

// Whether a const initializer opens an object literal.
bool jsObjectInit(const QString &code)
{
    const int eq = code.indexOf(QLatin1Char('='));
    if (eq < 0)
        return false;
    const int brace = code.indexOf(QLatin1Char('{'), eq + 1);
    if (brace < 0)
        return false;
    return !jsArrowHead(QStringView(code).sliced(eq + 1, brace - eq - 1).trimmed());
}

// Records the def with its comment and owner, then opens its body frame.
void jsRecord(JsNote *note, int line, const QString &trimmed, const QString &name)
{
    langPush(note->out, note->path, name, line, jsComment(*note->lines, line), trimmed, jsOwner(note->stack));
}

void jsConstDecl(JsNote *note, int line, const QString &code, const QString &trimmed, const QString &name)
{
    jsRecord(note, line, trimmed, name);
    const bool object = jsObjectInit(code);
    const int open = object ? code.lastIndexOf(QLatin1Char('{')) : -1;
    if (object && open >= 0) {
        note->stack.append({'o', name, QString()});
        const QStringList keys = jsPropKeys(code);
        for (const QString &key : keys)
            jsRecord(note, line, trimmed, key);
        langBraces(&note->stack, code, open + 1);
        return;
    }
    langBraces(&note->stack, code, 0);
}

void jsKeyDecl(JsNote *note, int line, const QString &code, const QString &trimmed, const QString &name)
{
    if (jsTop(note->stack).kind != 'o') {
        jsRecord(note, line, trimmed, name);
        return;
    }
    const QStringList keys = jsPropKeys(code);
    for (const QString &key : keys)
        jsRecord(note, line, trimmed, key);
}

} // namespace

// Records a function or class body def and opens its frame.
void jsBodyDecl(JsNote *note, int line, const QString &trimmed, const QString &name, char kind)
{
    jsRecord(note, line, trimmed, name);
    note->stack.append({kind == 't' ? 'c' : 'f', name, QString()});
}

// Holds the pending signature a method or class carries until its brace line.
void jsHoldSig(JsNote *note, const QString &trimmed, const QString &name, char kind)
{
    if (!note->hold) {
        note->hold = true;
        note->kind = kind;
        note->name = name;
        note->sig = trimmed;
        return;
    }
    note->sig += QLatin1Char(' ') + trimmed;
}

// The line holds or extends a pending signature; it opens no body itself.
QString jsHeldLine(JsNote *note, const QString &code, const QString &trimmed, const QString &name, char kind)
{
    if (name.isEmpty() && !note->hold)
        return {};
    jsHoldSig(note, trimmed, name, kind);
    langBraces(&note->stack, code, 0);
    return note->name;
}

// Records the held signature on its brace line and opens its frame.
void jsHeldDecl(JsNote *note, int line, const QString &code, const QString &trimmed, int open)
{
    note->hold = false;
    jsBodyDecl(note, line, note->sig + QLatin1Char(' ') + trimmed, note->name, note->kind);
    langBraces(&note->stack, code, open + 1);
}

// A shorthand key or key declaration records in its owner's body.
void jsKeyLine(JsNote *note, int line, const QString &code, const QString &trimmed, const QString &name)
{
    jsKeyDecl(note, line, code, trimmed, name);
    langBraces(&note->stack, code, 0);
}

// The key or body branch of a fresh line, when the head word is not const.
QString jsBodyFresh(JsNote *note, int line, const QString &code, const QString &trimmed, const QString &name,
                    char kind)
{
    if (kind == 'y' && !note->hold) {
        jsKeyLine(note, line, code, trimmed, name);
        return name;
    }
    const int open = code.indexOf(QLatin1Char('{'));
    if (open < 0) {
        // The signature spans lines; hold the pending name until the brace line.
        if (name.isEmpty() && !note->hold) {
            langBraces(&note->stack, code, 0);
            return {};
        }
        return jsHeldLine(note, code, trimmed, name, kind);
    }
    if (note->hold) {
        jsHeldDecl(note, line, code, trimmed, open);
        return note->name;
    }
    if (name.isEmpty()) {
        langBraces(&note->stack, code, 0);
        return {};
    }
    jsBodyDecl(note, line, trimmed, name, kind);
    langBraces(&note->stack, code, open + 1);
    return name;
}

QString jsFresh(JsNote *note, int line, const QString &code, const QString &trimmed)
{
    char kind = 0;
    const QString name = jsDeclName(code, jsTop(note->stack), &kind);
    if (kind == 'p') {
        jsConstDecl(note, line, code, trimmed, name);
        return name;
    }
    return jsBodyFresh(note, line, code, trimmed, name, kind);
}

void jsRead(JsNote *note, int line)
{
    const QString raw = note->lines->at(line - 1);
    const QString trimmed = raw.trimmed();
    // One pass blanks literals and comment text, so `/* head */ function
    // mid() {}` still declares mid and a comment opening after code never leaks.
    const QString code = langCode(trimmed, &note->raw, &note->block);
    if (code.trimmed().isEmpty())
        return;
    const QString declared = jsFresh(note, line, code, trimmed);
    langUseNote(note->path, note->uses, note->names, line, code, trimmed, declared, jsWordEdge);
}

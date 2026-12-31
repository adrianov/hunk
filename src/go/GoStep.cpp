// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GoNav.hpp"

#include "LangLex.hpp"
#include "LangTune.hpp"

#include "SyntaxRule.hpp"

namespace {

const LangFrame goTop(const QList<LangFrame> &stack)
{
    return stack.isEmpty() ? LangFrame() : stack.constLast();
}

// The first `{` at or after `from`, or -1.
int goOpenBrace(const QString &code, int from)
{
    return code.indexOf(QLatin1Char('{'), from);
}

void goRecord(GoNote *note, int line, const QString &trimmed, const QString &name, const QString &owner,
              const QString &fallback = {})
{
    const QString doc = goComment(*note->lines, line);
    langPush(note->out, note->path, name, line, doc.isEmpty() ? fallback : doc, trimmed, owner);
}

// A type body or group opens its named frame; the body braces count after it.
void goBodyOpen(GoNote *note, int line, const QString &code, const QString &trimmed, const QString &name, char kind,
                const QString &owner)
{
    goRecord(note, line, trimmed, name, owner);
    note->stack.append({kind, name, QString()});
    const int open = goOpenBrace(code, 0);
    langBraces(&note->stack, code, open < 0 ? code.size() : open + 1);
}

// A plain var or alias records and keeps the line's braces.
void goPlainOpen(GoNote *note, int line, const QString &code, const QString &trimmed, const QString &name,
                 const QString &owner, const QString &fallback = {})
{
    goRecord(note, line, trimmed, name, owner, fallback);
    langBraces(&note->stack, code, 0);
}

// A func or method whose parens stay open holds its signature; the joined
// form records when the parens close, and the body brace opens its frame.
bool goHold(GoNote *note, int line, const QString &code, const QString &trimmed, const QString &name, char kind,
            const QString &owner)
{
    if (kind != 'f')
        return false;
    const int parens = goParens(code);
    if (parens <= 0)
        return false;
    note->hold = true;
    note->kind = kind;
    note->name = name;
    note->owner = owner;
    note->line = line;
    note->depth = parens;
    note->sig = trimmed;
    return true;
}

} // namespace

// The close of a held signature: the balance carries across the lines of the
// signature, the joined form records with the comment above the def line, and
// the body brace opens the func frame.
QString goHeld(GoNote *note, const QString &code)
{
    // Every held line joins the signature, even middle lines whose parens
    // balance on their own; only the closing line records.
    note->sig += QLatin1Char(' ') + code.trimmed();
    note->depth += goParens(code);
    if (note->depth > 0)
        return note->name;
    goRecord(note, note->line, note->sig, note->name, note->owner);
    note->hold = false;
    const int close = code.lastIndexOf(QLatin1Char(')'));
    note->stack.append({'f', note->name, QString()});
    const int open = goOpenBrace(code, close + 1);
    langBraces(&note->stack, code, open < 0 ? code.size() : open + 1);
    return note->name;
}

// A var or const group closes with a bare `)`; braces never see it, so the
// group frame pops when the line head is one.
void goGroup(GoNote *note, const QString &code)
{
    if (goTop(note->stack).kind == 'g' && code.trimmed().startsWith(QLatin1String(")"))) {
        note->stack.removeLast();
        langBraces(&note->stack, code, 0);
    }
}

// Records the def and opens the frame its kind names.
QString goOpenDef(GoNote *note, int line, const QString &code, const QString &trimmed, const QString &name,
                  char kind, const QString &owner, const LangFrame &top)
{
    if (goHold(note, line, code, trimmed, name, kind, owner))
        return name;
    // A func or type body opens its named frame; vars, aliases, and body
    // members record plain.
    if (kind == 't' || kind == 'f')
        goBodyOpen(note, line, code, trimmed, name, kind, owner);
    else
        goPlainOpen(note, line, code, trimmed, name, owner, top.comment);
    return name;
}

// Records the line's def and updates the frame stack. Returns the declared name.
QString goFresh(GoNote *note, int line, const QString &code, const QString &trimmed)
{
    goGroup(note, code);
    if (note->hold)
        return goHeld(note, code);
    const LangFrame top = goTop(note->stack);
    char kind = 0;
    QString owner;
    // A line that starts inside an open member signature is its continuation,
    // never a member of its own.
    QString name;
    if (!note->cont)
        name = goDeclName(code, top, &kind, &owner);
    note->cont = (top.kind == 't' || top.kind == 'g') && goParens(code) > 0;
    if (kind == 'g') {
        note->stack.append({'g', QString(), goComment(*note->lines, line)});
        langBraces(&note->stack, code, 0);
        return {};
    }
    if (name.isEmpty()) {
        langBraces(&note->stack, code, 0);
        return {};
    }
    return goOpenDef(note, line, code, trimmed, name, kind, owner, top);
}


void goRead(GoNote *note, int line)
{
    const QString raw = note->lines->at(line - 1);
    const QString trimmed = raw.trimmed();
    // One pass blanks literals and comment text, so `/* note */ func real()
    // {}` still declares real and a comment opening after code never leaks.
    const QString code = langCode(trimmed, &note->raw, &note->block);
    if (code.trimmed().isEmpty())
        return;
    const QString declared = goFresh(note, line, code, trimmed);
    langUseNote(note->path, note->uses, note->names, line, code, trimmed, declared, goWordEdge);
}

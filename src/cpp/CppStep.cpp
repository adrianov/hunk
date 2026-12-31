// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

namespace {

void hold(CppNote *note, const CppClaim &next, const QString &code)
{
    if (code.indexOf(QLatin1Char('{')) >= 0)
        note->claim = next;
    else
        note->held = next;
}

CppClaim makeClaim(char kind, const QString &name, const QString &owner, int slot, int line, const QString &signature,
                   const QString &comment)
{
    CppClaim next;
    next.kind = kind;
    next.name = name;
    next.owner = owner;
    next.key = name;
    next.slot = slot;
    next.from = line;
    next.signature = signature;
    next.comment = comment;
    return next;
}

void claimFunc(CppNote *note)
{
    const int cut = note->pend.signature.lastIndexOf(QLatin1Char('{'));
    if (cut >= 0)
        note->pend.signature = note->pend.signature.left(cut).trimmed();
    const QString owner = note->pend.owner.isEmpty() ? cppClass(note->stack) : note->pend.owner;
    const int slot = cppPush(note->out, note->path, note->pend.name, note->pend.line, note->pend.comment,
                             note->pend.signature, owner);
    note->claim = makeClaim('f', note->pend.name, owner, slot, note->pend.line, note->pend.signature, note->pend.comment);
}

void closeParams(CppPending *pend, int line, const QString &raw, const QString &code)
{
    if (line == pend->line)
        return;
    pend->signature += QLatin1Char('\n') + raw.trimmed();
    pend->parens += cppParens(code);
    if (pend->parens <= 0)
        pend->params = false;
}

int pendMark(const QString &code)
{
    const int brace = code.indexOf(QLatin1Char('{'));
    const int semi = code.indexOf(QLatin1Char(';'));
    if (semi >= 0 && (brace < 0 || semi < brace))
        return -1;
    return brace >= 0 ? 1 : 0;
}

void keepTrailer(CppNote *note, int line, const QString &raw, const QString &trimmed, bool *again)
{
    if (line == note->pend.line)
        return;
    if (cppTrailer(trimmed)) {
        if (!trimmed.isEmpty())
            note->pend.signature += QLatin1Char('\n') + raw.trimmed();
        return;
    }
    note->pend = {};
    *again = true;
}

void finishPend(CppNote *note, int line, const QString &raw, const QString &code, const QString &trimmed, bool *again,
                bool closing)
{
    const int mark = pendMark(code);
    if (mark < 0) {
        note->pend = {};
        return;
    }
    if (mark > 0) {
        claimFunc(note);
        note->pend = {};
        return;
    }
    if (!closing)
        keepTrailer(note, line, raw, trimmed, again);
}

void claimType(CppNote *note, int line, const QString &raw, const QString &code, const QString &name, char kind)
{
    const QString owner = cppClass(note->stack);
    const QString comment = cppComment(*note->lines, line);
    const int slot = cppPush(note->out, note->path, name, line, comment, raw.trimmed(), owner);
    if (kind == 'u')
        return;
    hold(note, makeClaim(kind, name, owner, slot, line, raw.trimmed(), comment), code);
}

void startFunc(CppNote *note, int line, const QString &raw, const QString &code, const CppSig &sig, bool *again)
{
    note->pend.on = true;
    note->pend.line = line;
    note->pend.name = sig.name;
    note->pend.owner = sig.owner;
    note->pend.signature = raw.trimmed();
    note->pend.comment = cppComment(*note->lines, line);
    note->pend.parens = cppParens(code);
    note->pend.params = note->pend.parens > 0;
    *again = true;
}

bool claimKnown(CppNote *note, int line, const QString &raw, const QString &code)
{
    if (cppNamespace(code) && cppOpens(*note->lines, line, code, note->block)) {
        CppClaim next;
        next.kind = 'n';
        hold(note, next, code);
        return true;
    }
    char kind = 0;
    QString name;
    if (!cppTypeDecl(code, &name, &kind) || (kind != 'u' && !cppOpens(*note->lines, line, code, note->block)))
        return false;
    claimType(note, line, raw, code, name, kind);
    return true;
}

} // namespace

bool cppFeed(CppNote *note, int line, const QString &raw, const QString &code, const QString &trimmed, bool *again)
{
    if (!note->pend.on)
        return false;
    const bool closing = note->pend.params;
    if (closing)
        closeParams(&note->pend, line, raw, code);
    if (!note->pend.params)
        finishPend(note, line, raw, code, trimmed, again, closing);
    return true;
}

void cppFresh(CppNote *note, int line, const QString &raw, const QString &code, bool *again)
{
    if (note->pend.on || cppInFunc(note->stack) || claimKnown(note, line, raw, code))
        return;
    CppSig sig;
    if (cppFuncDecl(code, &sig))
        startFunc(note, line, raw, code, sig, again);
    else if (cppMember(note->stack, note->depth)) {
        QString var;
        if (cppVarDecl(code, &var, nullptr))
            cppPush(note->out, note->path, var, line, cppComment(*note->lines, line), raw.trimmed(), cppClass(note->stack));
    }
}

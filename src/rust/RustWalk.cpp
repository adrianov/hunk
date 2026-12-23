// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

#include "RubyDetail.hpp"

namespace {

void noteMember(RustNote *note, int line, const QString &raw, const QString &code)
{
    QString name;
    const char top = rustTop(note->stack);
    if (top == 's' && rustField(code, &name))
        rustPush(note->out, note->path, name, line, rustComment(*note->lines, line), raw.trimmed(), rustOwner(note->stack));
    else if (top == 'e' && rustVariant(code, &name))
        rustPush(note->out, note->path, name, line, rustComment(*note->lines, line), raw.trimmed(), rustOwner(note->stack));
}

void noteImpl(RustNote *note, int line, const QString &raw, const QString &code, const QString &owner)
{
    if (code.contains(QLatin1Char('{'))) {
        note->claim.kind = 'i';
        note->claim.name = owner;
        note->claim.owner = owner;
        note->claim.line = line;
        rustInline(note, code, 'i', owner, line, raw);
        return;
    }
    RustItem item;
    item.kind = 'i';
    item.name = owner;
    item.owner = owner;
    rustStart(note, line, raw, code, item);
}

void takeItem(RustNote *note, int line, const QString &raw, const QString &code, const RustItem &item)
{
    if (rustDone(item.kind, code, rustNest(code, 0)))
        rustClaim(note, line, raw, item);
    else
        rustStart(note, line, raw, code, item);
    if (item.kind == 's' || item.kind == 'e' || item.kind == 'r')
        rustInline(note, code, item.kind, item.name, line, raw);
}

void rustFresh(RustNote *note, int line, const QString &raw, const QString &code)
{
    const QString owner = rustImplOwner(code);
    if (!owner.isEmpty())
        return noteImpl(note, line, raw, code, owner);
    if (rustInFn(note->stack)) {
        RustItem nested;
        if (rustItem(code, &nested) && nested.kind == 'f')
            takeItem(note, line, raw, code, nested);
        return;
    }
    const char top = rustTop(note->stack);
    if (top == 's' || top == 'e')
        return noteMember(note, line, raw, code);
    RustItem item;
    if (rustItem(code, &item))
        takeItem(note, line, raw, code, item);
}

void finishImpl(RustNote *note, int line, const QString &raw, const QString &code)
{
    if (line != note->pend.line)
        note->pend.signature += QLatin1Char('\n') + raw.trimmed();
    if (!code.contains(QLatin1Char('{')))
        return;
    note->claim.kind = 'i';
    note->claim.name = note->pend.name;
    note->claim.owner = note->pend.owner;
    note->claim.line = note->pend.line;
    note->pend = {};
}

void rustRead(RustNote *note, int line)
{
    const QString raw = note->lines->at(line - 1);
    const QString code = note->codes->at(line - 1);
    if (note->pend.on && note->pend.kind == 'i')
        finishImpl(note, line, raw, code);
    else if (note->pend.on)
        rustFinish(note, line, raw, code);
    else
        rustFresh(note, line, raw, code);
    rustBraces(note, line, code);
    if (!code.contains(QLatin1Char('{')))
        note->claim = {};
}

} // namespace

int rustPush(QHash<QString, QList<LangDef>> *out, const QString &path, const QString &name, int line,
             const QString &comment, const QString &signature, const QString &owner)
{
    if (!out || name.isEmpty())
        return -1;
    LangDef def;
    def.path = path;
    def.line = line;
    def.comment = comment;
    def.signature = signature;
    def.owner = owner;
    (*out)[name].append(def);
    return (*out)[name].size() - 1;
}

QString rustOwner(const QList<RustFrame> &stack)
{
    for (int i = stack.size() - 1; i >= 0; --i) {
        const char kind = stack.at(i).kind;
        if (kind == 'i' || kind == 'r' || kind == 's' || kind == 'e' || kind == 'm')
            return stack.at(i).name;
    }
    return {};
}

bool rustInFn(const QList<RustFrame> &stack)
{
    for (const RustFrame &frame : stack) {
        if (frame.kind == 'f')
            return true;
    }
    return false;
}

char rustTop(const QList<RustFrame> &stack)
{
    return stack.isEmpty() ? 0 : stack.constLast().kind;
}

void rustWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out, QList<RustFn> *funcs)
{
    const QStringList codes = rustCodes(lines);
    RustNote note;
    note.out = out;
    note.funcs = funcs;
    note.path = path;
    note.lines = &lines;
    note.codes = &codes;
    for (int line = 1; line <= lines.size(); ++line)
        rustRead(&note, line);
    while (!note.stack.isEmpty())
        rustPop(&note, lines.size());
}

QList<RustFn> rustFns(const QStringList &lines)
{
    QList<RustFn> funcs;
    rustWalk(lines, {}, nullptr, &funcs);
    return funcs;
}

namespace {

struct ReadySlot {
    QString root;
    QString path;
    RustReady ready;
};

QList<ReadySlot> g_ready;

} // namespace

RustReady rustReady(const QString &root, const QString &path)
{
    const QStringList lines = linesFor(root, path);
    for (const ReadySlot &slot : g_ready) {
        if (slot.root == root && slot.path == path && slot.ready.lines == lines)
            return slot.ready;
    }
    RustReady ready;
    ready.lines = lines;
    ready.codes = rustCodes(lines);
    ready.funcs = rustFns(lines);
    if (g_ready.size() >= 8)
        g_ready.removeFirst();
    g_ready.append(ReadySlot{root, path, ready});
    return ready;
}

void rustForget()
{
    g_ready.clear();
}

RustFn rustFnAt(const QList<RustFn> &funcs, int line)
{
    RustFn best;
    int span = -1;
    for (const RustFn &fn : funcs) {
        if (line < fn.from || line > fn.to)
            continue;
        const int wide = fn.to - fn.from;
        if (span >= 0 && wide >= span)
            continue;
        best = fn;
        span = wide;
    }
    return best;
}

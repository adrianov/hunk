// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

namespace {

QString bodyOf(const QStringList &lines, int from, int to)
{
    if (from <= 0 || to < from)
        return {};
    QStringList body;
    for (int at = from; at <= qMin(to, from + 39); ++at)
        body.append(lines.at(at - 1));
    return body.join(QLatin1Char('\n'));
}

void fillBody(RustNote *note, const RustFrame &frame, int endLine)
{
    if (!note->out || frame.slot < 0 || frame.key.isEmpty())
        return;
    QList<LangDef> &list = (*note->out)[frame.key];
    if (frame.slot >= list.size())
        return;
    const int from = frame.kind == 'f' ? frame.braceLine : frame.braceLine + 1;
    list[frame.slot].body = bodyOf(*note->lines, from, endLine);
}

void noteFn(RustNote *note, const RustFrame &frame, int line)
{
    if (frame.kind != 'f' || !note->funcs)
        return;
    RustFn fn;
    fn.from = frame.from;
    fn.to = line;
    fn.owner = frame.owner;
    note->funcs->append(fn);
}

RustFrame makeFrame(const RustPend &use, int depth, int line)
{
    RustFrame frame;
    frame.depth = depth;
    frame.kind = use.kind ? use.kind : 'b';
    frame.name = use.name;
    frame.owner = use.owner;
    frame.key = use.name;
    frame.slot = use.slot;
    frame.from = use.line;
    frame.braceLine = line;
    return frame;
}

} // namespace

bool rustOpens(char kind)
{
    return kind == 'f' || kind == 's' || kind == 'e' || kind == 'r' || kind == 'm' || kind == 'a' || kind == 'i';
}

void rustPop(RustNote *note, int line)
{
    const RustFrame frame = note->stack.takeLast();
    noteFn(note, frame, line);
    fillBody(note, frame, line);
}

void rustOpenBrace(RustNote *note, int line)
{
    ++note->depth;
    RustPend use = note->claim;
    note->claim = {};
    if (!rustOpens(use.kind))
        use = {};
    note->stack.append(makeFrame(use, note->depth, line));
}

void rustCloseBrace(RustNote *note, int line)
{
    note->depth = qMax(0, note->depth - 1);
    while (!note->stack.isEmpty() && note->stack.constLast().depth > note->depth)
        rustPop(note, line);
}

void rustBraces(RustNote *note, int line, const QString &code)
{
    for (const QChar ch : code) {
        if (ch == QLatin1Char('{'))
            rustOpenBrace(note, line);
        else if (ch == QLatin1Char('}'))
            rustCloseBrace(note, line);
    }
}

void rustClaim(RustNote *note, int line, const QString &raw, const RustItem &item)
{
    const bool pend = note->pend.on;
    const QString owner = item.owner.isEmpty() ? rustOwner(note->stack) : item.owner;
    const int at = pend ? note->pend.line : line;
    const QString signature = pend ? note->pend.signature : raw.trimmed();
    const int slot = rustPush(note->out, note->path, item.name, at, rustComment(*note->lines, at), signature, owner);
    if (!rustOpens(item.kind))
        return;
    note->claim.kind = item.kind;
    note->claim.name = item.name;
    note->claim.owner = owner;
    note->claim.slot = slot;
    note->claim.line = at;
}

void rustStart(RustNote *note, int line, const QString &raw, const QString &code, const RustItem &item)
{
    note->pend.on = true;
    note->pend.kind = item.kind;
    note->pend.line = line;
    note->pend.name = item.name;
    note->pend.owner = item.owner;
    note->pend.signature = raw.trimmed();
    note->pend.nest = rustNest(code, 0);
}

void rustFinish(RustNote *note, int line, const QString &raw, const QString &code)
{
    if (line != note->pend.line)
        note->pend.signature += QLatin1Char('\n') + raw.trimmed();
    note->pend.nest = rustNest(code, note->pend.nest);
    if (!rustDone(note->pend.kind, code, note->pend.nest))
        return;
    RustItem item;
    item.kind = note->pend.kind;
    item.name = note->pend.name;
    item.owner = note->pend.owner;
    rustClaim(note, line, raw, item);
    note->pend = {};
}

namespace {

QString bodyOf(const QString &code)
{
    const int open = code.indexOf(QLatin1Char('{'));
    if (open < 0)
        return {};
    const int close = code.indexOf(QLatin1Char('}'), open);
    return code.mid(open + 1, (close < 0 ? code.size() : close) - open - 1);
}

void notePiece(RustNote *note, const QString &piece, char kind, const QString &owner, int line, const QString &raw)
{
    QString name;
    RustItem item;
    if (kind == 's' && rustField(piece, &name))
        rustPush(note->out, note->path, name, line, {}, raw.trimmed(), owner);
    else if (kind == 'e' && rustVariant(piece, &name))
        rustPush(note->out, note->path, name, line, {}, raw.trimmed(), owner);
    else if ((kind == 'i' || kind == 'r') && rustItem(piece, &item) && item.kind == 'f')
        rustPush(note->out, note->path, item.name, line, {}, raw.trimmed(), owner);
}

bool pieceEnd(const QString &body, int at, int nest)
{
    return at == body.size() || (nest == 0 && body.at(at) == QLatin1Char(','));
}

} // namespace

void rustInline(RustNote *note, const QString &code, char kind, const QString &owner, int line, const QString &raw)
{
    const QString body = bodyOf(code);
    int from = 0;
    int nest = 0;
    for (int at = 0; at <= body.size(); ++at) {
        if (at < body.size())
            nest = rustNest(QString(body.at(at)), nest);
        if (!pieceEnd(body, at, nest))
            continue;
        notePiece(note, body.mid(from, at - from), kind, owner, line, raw);
        from = at + 1;
    }
}

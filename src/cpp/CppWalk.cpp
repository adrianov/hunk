// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

namespace {

QString bodyOf(const QStringList &lines, int from, int to)
{
    if (from <= 0 || to < from)
        return {};
    const int last = qMin(to, from + 39);
    QStringList body;
    for (int at = from; at <= last; ++at)
        body.append(lines.at(at - 1));
    return body.join(QLatin1Char('\n'));
}

void fillBody(QHash<QString, QList<LangDef>> *out, const CppFrame &frame, const QStringList &lines, int endLine)
{
    if (!out || frame.slot < 0 || frame.key.isEmpty())
        return;
    QList<LangDef> &list = (*out)[frame.key];
    if (frame.slot >= list.size())
        return;
    if (endLine == frame.braceLine) {
        list[frame.slot].signature = lines.at(frame.braceLine - 1).trimmed();
        list[frame.slot].body.clear();
        return;
    }
    const int from = frame.kind == 'f' ? frame.braceLine : frame.braceLine + 1;
    list[frame.slot].body = bodyOf(lines, from, endLine);
}

void popFrame(CppNote *note, int line)
{
    const CppFrame frame = note->stack.takeLast();
    if (frame.kind == 'f' && note->funcs) {
        CppFunc fn;
        fn.from = frame.from;
        fn.to = line;
        fn.owner = frame.owner;
        note->funcs->append(fn);
    }
    fillBody(note->out, frame, *note->lines, line);
}

void takeEnum(CppNote *note, const CppFrame &frame, const QString &code, int at)
{
    if (frame.kind != 'e')
        return;
    const QString rest = code.mid(at + 1);
    const int end = rest.indexOf(QLatin1Char('}'));
    cppIdents(end < 0 ? rest : rest.left(end), frame.name, frame.braceLine, frame.signature, note->path, note->out);
}

CppFrame makeFrame(const CppClaim &use, int depth, int line)
{
    CppFrame frame;
    frame.depth = depth;
    frame.kind = use.kind ? use.kind : 'b';
    frame.name = use.name;
    frame.owner = use.owner;
    frame.key = use.key;
    frame.slot = use.slot;
    frame.from = use.from;
    frame.braceLine = line;
    frame.signature = use.signature;
    frame.comment = use.comment;
    return frame;
}

void openBrace(CppNote *note, int line, const QString &code, int at)
{
    ++note->depth;
    const bool useHeld = !note->claim.kind && note->held.kind;
    const CppClaim use = useHeld ? note->held : note->claim;
    if (useHeld)
        note->held = {};
    const CppFrame frame = makeFrame(use, note->depth, line);
    note->stack.append(frame);
    note->claim = {};
    takeEnum(note, frame, code, at);
}

void closeBrace(CppNote *note, int line)
{
    note->depth = qMax(0, note->depth - 1);
    while (!note->stack.isEmpty() && note->stack.constLast().depth > note->depth)
        popFrame(note, line);
}

void enumRest(CppNote *note, int line, const QString &code)
{
    if (note->stack.isEmpty() || note->stack.constLast().kind != 'e')
        return;
    const CppFrame &top = note->stack.constLast();
    const int end = code.indexOf(QLatin1Char('}'));
    const QString part = end < 0 ? code : code.left(end);
    cppIdents(part, top.name, line, top.signature, note->path, note->out);
}

void cppRead(CppNote *note, int line)
{
    const QString raw = note->lines->at(line - 1);
    const QString code = cppCode(raw, &note->block);
    bool again = false;
    do {
        again = false;
        note->claim = {};
        const bool fed = cppFeed(note, line, raw, code, code.trimmed(), &again);
        if (!fed && !again)
            cppFresh(note, line, raw, code, &again);
        if (!again)
            enumRest(note, line, code);
    } while (again);
    cppBraces(note, line, code);
}

} // namespace

void cppBraces(CppNote *note, int line, const QString &code)
{
    for (int i = 0; i < code.size(); ++i) {
        const QChar ch = code.at(i);
        if (ch == QLatin1Char('{'))
            openBrace(note, line, code, i);
        else if (ch == QLatin1Char('}'))
            closeBrace(note, line);
    }
}

void cppFlush(CppNote *note)
{
    const int end = note->lines->size();
    while (!note->stack.isEmpty())
        popFrame(note, end);
}

void cppWalk(const QStringList &lines, const QString &path, QHash<QString, QList<LangDef>> *out, QList<CppFunc> *funcs)
{
    CppNote note;
    note.out = out;
    note.funcs = funcs;
    note.path = path;
    note.lines = &lines;
    for (int line = 1; line <= lines.size(); ++line)
        cppRead(&note, line);
    cppFlush(&note);
}

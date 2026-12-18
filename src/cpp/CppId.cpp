// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "CppNav.hpp"

namespace {

const char *kTag[] = {"class", "struct", "enum", nullptr};

bool skipIdent(const QString &word, const QString &owner)
{
    if (word == owner || cppListed(cppStmt(), word) || cppListed(cppSpec(), word))
        return true;
    return cppListed(kTag, word);
}

void takePiece(const QString &part, int from, int to, const QString &owner, int line, const QString &header,
               const QString &path, QHash<QString, QList<LangDef>> *out)
{
    const QStringList words = cppWords(part, from, to);
    if (words.isEmpty() || skipIdent(words.constFirst(), owner))
        return;
    const QString word = words.constFirst();
    cppPush(out, path, word, line, header, part.mid(from, to - from).trimmed(), owner);
}

} // namespace

int cppPush(QHash<QString, QList<LangDef>> *out, const QString &path, const QString &name, int line,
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

bool pieceEnd(const QString &part, int i, int angle)
{
    if (i == part.size())
        return true;
    return angle == 0 && part.at(i) == QLatin1Char(',');
}

void bumpAngle(QChar ch, int *angle)
{
    if (ch == QLatin1Char('<'))
        ++*angle;
    else if (ch == QLatin1Char('>') && *angle > 0)
        --*angle;
}

void cppIdents(const QString &part, const QString &owner, int line, const QString &header, const QString &path,
               QHash<QString, QList<LangDef>> *out)
{
    int angle = 0;
    int from = 0;
    for (int i = 0; i <= part.size(); ++i) {
        if (!pieceEnd(part, i, angle)) {
            bumpAngle(part.at(i), &angle);
            continue;
        }
        takePiece(part, from, i, owner, line, header, path, out);
        from = i + 1;
    }
}

QString cppClass(const QList<CppFrame> &stack)
{
    for (int i = stack.size() - 1; i >= 0; --i) {
        if (stack.at(i).kind == 'c')
            return stack.at(i).name;
    }
    return {};
}

bool cppInFunc(const QList<CppFrame> &stack)
{
    for (const CppFrame &frame : stack) {
        if (frame.kind == 'f')
            return true;
    }
    return false;
}

bool cppMember(const QList<CppFrame> &stack, int depth)
{
    if (stack.isEmpty())
        return depth == 0;
    const CppFrame &top = stack.constLast();
    if (top.kind == 'f' || top.kind == 'b' || top.kind == 'e')
        return false;
    return depth == top.depth;
}

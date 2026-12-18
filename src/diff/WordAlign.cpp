// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDetail.hpp"

#include "WordScan.hpp"

namespace {

int tokenStop(const QList<WordTok> &tokens)
{
    return tokens.isEmpty() ? 0 : tokens.last().end;
}

void addPart(QList<WordPart> *parts, int leftAt, int leftLen, int rightAt, int rightLen)
{
    if (leftLen > 0 || rightLen > 0)
        parts->push_back(WordPart{leftAt, leftLen, rightAt, rightLen});
}

void addTail(QList<WordPart> *parts, const QList<WordTok> &left, const QList<WordTok> &right, int leftAt, int rightAt)
{
    if (leftAt < left.size())
        addPart(parts, left.at(leftAt).start, tokenStop(left) - left.at(leftAt).start, tokenStop(right), 0);
    else if (rightAt < right.size())
        addPart(parts, tokenStop(left), 0, right.at(rightAt).start, tokenStop(right) - right.at(rightAt).start);
}

int tokenFrom(const QList<WordTok> &tokens, int at)
{
    return at < tokens.size() ? tokens.at(at).start : tokenStop(tokens);
}

bool takeEqual(QList<WordPart> *parts, const QList<WordTok> &left, const QList<WordTok> &right,
               const QVector<char> &leftMatch, const QVector<char> &rightMatch, int *leftAt, int *rightAt)
{
    if (*leftAt >= left.size() || *rightAt >= right.size())
        return false;
    if (!leftMatch.at(*leftAt) || !rightMatch.at(*rightAt))
        return false;
    const WordTok &oldTok = left.at(*leftAt);
    const WordTok &newTok = right.at(*rightAt);
    addPart(parts, oldTok.start, oldTok.end - oldTok.start, newTok.start, newTok.end - newTok.start);
    ++*leftAt;
    ++*rightAt;
    return true;
}

int skipUnmatched(const QList<WordTok> &tokens, const QVector<char> &match, int at)
{
    while (at < tokens.size() && !match.at(at))
        ++at;
    return at;
}

void takeChange(QList<WordPart> *parts, const QList<WordTok> &left, const QList<WordTok> &right,
                const QVector<char> &leftMatch, const QVector<char> &rightMatch, int *leftAt, int *rightAt)
{
    const int oldAt = skipUnmatched(left, leftMatch, *leftAt);
    const int newAt = skipUnmatched(right, rightMatch, *rightAt);
    addPart(parts, tokenFrom(left, *leftAt), tokenFrom(left, oldAt) - tokenFrom(left, *leftAt), tokenFrom(right, *rightAt),
            tokenFrom(right, newAt) - tokenFrom(right, *rightAt));
    *leftAt = oldAt;
    *rightAt = newAt;
}

void collectParts(const QList<WordTok> &left, const QList<WordTok> &right, const QVector<char> &leftMatch,
                  const QVector<char> &rightMatch, QList<WordPart> *parts)
{
    int leftAt = 0;
    int rightAt = 0;
    while (leftAt < left.size() || rightAt < right.size()) {
        if (takeEqual(parts, left, right, leftMatch, rightMatch, &leftAt, &rightAt))
            continue;
        if (leftAt >= left.size() || rightAt >= right.size()) {
            addTail(parts, left, right, leftAt, rightAt);
            return;
        }
        takeChange(parts, left, right, leftMatch, rightMatch, &leftAt, &rightAt);
    }
}

void putWhole(const QString &left, const QString &right, QList<WordPart> *parts)
{
    addPart(parts, 0, left.size(), 0, right.size());
}

} // namespace

void wordParts(const QString &left, const QString &right, QList<WordPart> *parts)
{
    parts->clear();
    if (left == right) {
        putWhole(left, right, parts);
        return;
    }
    const QList<WordTok> leftTokens = wordTokens(left);
    const QList<WordTok> rightTokens = wordTokens(right);
    if (leftTokens.isEmpty() || rightTokens.isEmpty() || wordTooLong(leftTokens, rightTokens)) {
        putWhole(left, right, parts);
        return;
    }
    QVector<char> leftMatch;
    QVector<char> rightMatch;
    if (!wordMatched(leftTokens, rightTokens, &leftMatch, &rightMatch)) {
        putWhole(left, right, parts);
        return;
    }
    collectParts(leftTokens, rightTokens, leftMatch, rightMatch, parts);
}

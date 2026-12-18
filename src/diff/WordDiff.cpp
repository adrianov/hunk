// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDetail.hpp"

#include "WordScan.hpp"

namespace {

void appendSpan(QList<WordSpan> *spans, int start, int end, bool changed)
{
    if (end <= start)
        return;
    if (!spans->isEmpty() && spans->last().changed == changed && spans->last().end == start)
        spans->last().end = end;
    else
        spans->push_back(WordSpan{start, end, changed});
}

void spansFor(const QList<WordTok> &tokens, const QVector<char> &match, QList<WordSpan> *out)
{
    for (int index = 0; index < tokens.size(); ++index)
        appendSpan(out, tokens.at(index).start, tokens.at(index).end, !match.at(index));
}

void markWhole(const QString &text, QList<WordSpan> *spans)
{
    appendSpan(spans, 0, text.size(), true);
}

} // namespace

void wordDiff(const QString &left, const QString &right, QList<WordSpan> *leftSpans, QList<WordSpan> *rightSpans)
{
    if (left == right)
        return;
    const QList<WordTok> leftTokens = wordTokens(left);
    const QList<WordTok> rightTokens = wordTokens(right);
    if (leftTokens.isEmpty() && rightTokens.isEmpty())
        return;
    if (wordTooLong(leftTokens, rightTokens)) {
        markWhole(left, leftSpans);
        markWhole(right, rightSpans);
        return;
    }
    QVector<char> leftMatch;
    QVector<char> rightMatch;
    if (!wordMatched(leftTokens, rightTokens, &leftMatch, &rightMatch))
        return;
    spansFor(leftTokens, leftMatch, leftSpans);
    spansFor(rightTokens, rightMatch, rightSpans);
}

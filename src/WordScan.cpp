// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "WordScan.hpp"

namespace {

bool wordChar(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_');
}

int tokenEnd(const QString &line, int index, bool word)
{
    int end = index + 1;
    while (end < line.size() && wordChar(line.at(end)) == word)
        ++end;
    return end;
}

QString tokenKey(const QString &line, int start, int end, bool word)
{
    const QString text = line.mid(start, end - start);
    return word ? text.toLower() : text;
}

int &cellAt(QVector<int> &table, int cols, int row, int col)
{
    return table[row * (cols + 1) + col];
}

const int &cellAt(const QVector<int> &table, int cols, int row, int col)
{
    return table[row * (cols + 1) + col];
}

void fillCell(QVector<int> &table, const QList<WordTok> &left, const QList<WordTok> &right, int row, int col)
{
    const int cols = right.size();
    if (left.at(row - 1).key == right.at(col - 1).key)
        cellAt(table, cols, row, col) = cellAt(table, cols, row - 1, col - 1) + 1;
    else
        cellAt(table, cols, row, col) = qMax(cellAt(table, cols, row - 1, col), cellAt(table, cols, row, col - 1));
}

QVector<int> lcsTable(const QList<WordTok> &left, const QList<WordTok> &right)
{
    const int rows = left.size();
    const int cols = right.size();
    QVector<int> table((rows + 1) * (cols + 1), 0);
    for (int row = 1; row <= rows; ++row) {
        for (int col = 1; col <= cols; ++col)
            fillCell(table, left, right, row, col);
    }
    return table;
}

void stepMatch(const QVector<int> &table, const QList<WordTok> &left, const QList<WordTok> &right, int *row, int *col,
               QVector<char> *leftMatch, QVector<char> *rightMatch)
{
    const int cols = right.size();
    if (left.at(*row - 1).key == right.at(*col - 1).key) {
        (*leftMatch)[*row - 1] = 1;
        (*rightMatch)[*col - 1] = 1;
        --*row;
        --*col;
        return;
    }
    if (cellAt(table, cols, *row - 1, *col) >= cellAt(table, cols, *row, *col - 1))
        --*row;
    else
        --*col;
}

void walkLcs(const QVector<int> &table, const QList<WordTok> &left, const QList<WordTok> &right, QVector<char> *leftMatch,
             QVector<char> *rightMatch)
{
    int row = left.size();
    int col = right.size();
    while (row > 0 && col > 0)
        stepMatch(table, left, right, &row, &col, leftMatch, rightMatch);
}

bool hasLetter(const QString &key)
{
    for (const QChar &ch : key) {
        if (ch.isLetterOrNumber())
            return true;
    }
    return false;
}

bool sharesWord(const QList<WordTok> &tokens, const QVector<char> &match)
{
    for (int index = 0; index < tokens.size(); ++index) {
        if (match.at(index) && hasLetter(tokens.at(index).key))
            return true;
    }
    return false;
}

} // namespace

QList<WordTok> wordTokens(const QString &line)
{
    QList<WordTok> tokens;
    int index = 0;
    while (index < line.size()) {
        const bool word = wordChar(line.at(index));
        const int end = tokenEnd(line, index, word);
        WordTok token;
        token.start = index;
        token.end = end;
        token.key = tokenKey(line, index, end, word);
        tokens.push_back(token);
        index = end;
    }
    return tokens;
}

bool wordTooLong(const QList<WordTok> &left, const QList<WordTok> &right)
{
    return left.size() > 400 || right.size() > 400;
}

bool wordMatched(const QList<WordTok> &left, const QList<WordTok> &right, QVector<char> *leftMatch,
                 QVector<char> *rightMatch)
{
    *leftMatch = QVector<char>(left.size(), 0);
    *rightMatch = QVector<char>(right.size(), 0);
    walkLcs(lcsTable(left, right), left, right, leftMatch, rightMatch);
    return sharesWord(left, *leftMatch);
}

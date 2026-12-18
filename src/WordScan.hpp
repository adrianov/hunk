// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QList>
#include <QString>
#include <QVector>

struct WordTok {
    int start = 0;
    int end = 0;
    QString key;
};

QList<WordTok> wordTokens(const QString &line);
bool wordTooLong(const QList<WordTok> &left, const QList<WordTok> &right);
// Fills match flags for the shared tokens. False when the lines share no word.
bool wordMatched(const QList<WordTok> &left, const QList<WordTok> &right, QVector<char> *leftMatch,
                 QVector<char> *rightMatch);

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QList>
#include <QString>

struct RawLine {
    QChar kind = QLatin1Char(' ');
    QString text;
    int left = 0;
    int right = 0;
};

struct ParseCursor {
    FileDiff file;
    QList<RawLine> lines;
    bool inHunk = false;
    bool skipping = false;
    int left = 0;
    int right = 0;
};

QString expandTabs(const QString &text);
// A very long line shows only this prefix, so wrap and paint stay responsive.
QString shownLine(const QString &text);
// Drop the indent shared by every non-blank line. Tabs count as spaces.
QString dedent(const QString &text);
// Comment body ready for Markdown: marks gone, extra blank lines collapsed.
QString noteText(const QString &comment);
int readPath(const QString &text, int index, QString *path);
bool sameGitPath(const QString &line, QString *path);
QString pathAfter(const QString &line);
void wordDiff(const QString &left, const QString &right, QList<WordSpan> *leftSpans, QList<WordSpan> *rightSpans);

// One aligned piece of a line. A zero length is an insertion on the other side.
struct WordPart {
    int leftAt = 0;
    int leftLen = 0;
    int rightAt = 0;
    int rightLen = 0;
};

void wordParts(const QString &left, const QString &right, QList<WordPart> *parts);
QList<DiffRow> zipRows(const QList<RawLine> &raw);
void finishFile(ParseCursor &cur, DiffDoc &doc);
bool startFile(ParseCursor &cur, DiffDoc &doc, const QString &line);
bool takeHeader(ParseCursor &cur, const QString &line);
bool takeHunk(ParseCursor &cur, const QString &line);
void takeRow(ParseCursor &cur, const QString &line);

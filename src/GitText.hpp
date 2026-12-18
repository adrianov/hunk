// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"

#include <QStringList>

// Original text of one side, split the same way the gap fill counts lines.
// `ends` matches `lines`: 0 has no newline, 1 is LF, 2 is CRLF.
struct SideText {
    QStringList lines;
    QList<int> ends;
    bool missing = false;
};

QString revPath(const FileDiff &file, bool old);
QString revertPath(const FileDiff &file);
SideText loadSide(const QString &root, const QString &rev, const QString &path);
bool fileCovered(const QList<DiffRow> &rows, int leftCount, int rightCount);
QByteArray joinLines(const QStringList &lines, const QList<int> &ends);

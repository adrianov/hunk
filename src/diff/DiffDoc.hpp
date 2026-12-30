// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

// One word-level highlight range inside a diff line.
struct WordSpan {
    int start = 0;
    int end = 0;
    bool changed = false;
};

enum class SynKind { Plain, Comment, String, Number, Keyword, Type, Method, Variable, Strong, Emph, Strike };

// One syntax-colored range inside a diff line.
struct SynSpan {
    int start = 0;
    int end = 0;
    SynKind kind = SynKind::Plain;
};

// One visual line after a row is wrapped to the pane width.
struct WrapSpan {
    int start = 0;
    int end = 0;
};

// One painted run: syntax color, word change, and a wrap break.
struct Piece {
    int start = 0;
    int end = 0;
    SynKind kind = SynKind::Plain;
    bool changed = false;
    bool newLine = false;
};

enum class RowKind { Context, Add, Del, Mod };

// How strongly a changed line is painted against the last review.
enum class RowHeat { Open, Seen, Fresh };

// One visual row. A modification pairs an old line with a new line.
struct DiffRow {
    RowKind kind = RowKind::Context;
    bool gap = false;
    int leftNum = 0;
    int rightNum = 0;
    QString leftText;
    QString rightText;
    QList<WordSpan> leftSpans;
    QList<WordSpan> rightSpans;
    QList<SynSpan> leftSyn;
    QList<SynSpan> rightSyn;
    QList<Piece> leftPiece;
    QList<Piece> rightPiece;
    RowHeat heat = RowHeat::Open;
};

// First and last git revision of one file: author, email, and author time in milliseconds.
struct FileLife {
    QString createdBy;
    QString createdMail;
    qint64 createdAt = 0;
    QString editedBy;
    QString editedMail;
    qint64 editedAt = 0;
};

// One file from a unified diff.
struct FileDiff {
    QString oldPath;
    QString newPath;
    bool added = false;
    bool removed = false;
    bool binary = false;
    // Open beside the changeset. Its check closes it instead of marking it reviewed.
    bool opened = false;
    // Shown as the file itself, with no old side to compare.
    bool plain = false;
    // Syntax colors are filled the first time a row of this file is shown.
    bool colored = false;
    // Minified JavaScript or CSS: the opening comment stays, and the packed body is shown as type and size.
    bool packed = false;
    // Full Project lists the path first and reads the body when the file is shown.
    bool pending = false;
    int guessRows = 0;
    int adds = 0;
    int dels = 0;
    qint64 modified = 0;
    QString createdBy;
    QString createdMail;
    qint64 createdAt = 0;
    QString editedBy;
    QString editedMail;
    qint64 editedAt = 0;
    QList<DiffRow> rows;

    QString path() const
    {
        if (!newPath.isEmpty() && newPath != QLatin1String("/dev/null"))
            return newPath;
        return oldPath;
    }

    QString title() const;
    QString shortName() const;
    QString lifeText() const;
    QString lifeTip() const;
    QString markTip() const;

    QString folder() const
    {
        const QString p = path();
        const int slash = p.lastIndexOf(QLatin1Char('/'));
        return slash >= 0 ? p.left(slash) : QString();
    }

    // One pane when there is nothing to compare: a new file, including a new
    // binary or picture, or an unchanged file shown as itself.
    bool singlePane() const
    {
        if (removed)
            return false;
        if (added || plain)
            return true;
        if (binary || rows.isEmpty())
            return false;
        if (adds == 0 && dels == 0)
            return true;
        for (const DiffRow &row : rows) {
            if (row.kind != RowKind::Add)
                return false;
        }
        return true;
    }
};

struct DiffDoc {
    QList<FileDiff> files;
};

void storeLife(FileDiff *file, const FileLife &life);
// Copy created and modified fields onto files in `into` that share a path with `from`.
void copyLife(DiffDoc *into, const DiffDoc &from);
// Header date: Today, Yesterday, or the locale date. Empty when the stamp is missing.
QString lifeDay(qint64 when);
// Header clock in the locale short time. Empty when the stamp is missing.
QString lifeClock(qint64 when);
// Tip time: the header date and clock together.
QString lifeWhen(qint64 when);

// Natural name order: digit runs compare as numbers, so 64x64 comes before 256x256.
bool nameBefore(const QString &left, const QString &right);
// File indexes in the same order as the file list: root first, then folders.
QList<int> listedOrder(const DiffDoc &doc);
// Worktree last-modified time for each file that still exists on disk.
void seedModified(DiffDoc *doc, const QString &root);
void seedModified(FileDiff *file, const QString &root);
// Both sides of `path`, unchanged. Line numbers match the file.
FileDiff unchangedFile(const QString &path, const QStringList &lines);
// Keep a minified JavaScript or CSS file's opening comment and mark the packed body.
void packJs(FileDiff *file);
// Worktree file as itself: text rows, or a picture, binary, or minified JavaScript or CSS.
bool loadWorkFile(const QString &root, const QString &path, FileDiff *file);
// Same as `loadWorkFile`, marked opened so the check closes it.
bool loadPlain(const QString &root, const QString &path, FileDiff *file);
// Read a Full Project stub. Leaves a loaded file unchanged.
bool loadPending(FileDiff *file, const QString &root);
// Picture files the diff draws instead of source rows.
bool pictureFile(const QString &path);
int fileNamed(const DiffDoc &doc, const QString &path);
// Row for `line`. `prior` prefers the old side, where a removed definition still sits.
int rowForLine(const FileDiff &file, int line, bool *oldSide, bool prior = false);
// Unified diff for one file, or for several files in list order. Empty when nothing changed.
QString unifiedDiff(const FileDiff &file);
QString filesDiff(const DiffDoc &doc, const QList<int> &files);

struct LineHit {
    int file = -1;
    int row = -1;
};

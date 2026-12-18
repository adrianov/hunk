// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffRevert.hpp"

#include <QDebug>

namespace {

int g_fails = 0;

void check(bool ok, const char *text, int line)
{
    if (ok)
        return;
    qCritical() << "fail" << text << "at" << line;
    ++g_fails;
}

#define CHECK(cond) check(static_cast<bool>(cond), #cond, __LINE__)

DiffRow row(RowKind kind, int leftNum, int rightNum, const QString &left, const QString &right)
{
    DiffRow line;
    line.kind = kind;
    line.leftNum = leftNum;
    line.rightNum = rightNum;
    line.leftText = left;
    line.rightText = right;
    return line;
}

QList<DiffRow> sampleRows()
{
    return {row(RowKind::Context, 1, 1, QStringLiteral("keep"), QStringLiteral("keep")),
            row(RowKind::Mod, 2, 2, QStringLiteral("old"), QStringLiteral("new")),
            row(RowKind::Add, 0, 3, QString(), QStringLiteral("extra")),
            row(RowKind::Context, 3, 4, QStringLiteral("tail"), QStringLiteral("tail")),
            row(RowKind::Del, 4, 0, QStringLiteral("gone"), QString())};
}

RevertPick entire(int index)
{
    RevertPick pick;
    pick.row = index;
    pick.entire = true;
    return pick;
}

RevertPick slice(bool old, int start, int end)
{
    RevertPick pick;
    pick.row = 0;
    pick.old = old;
    pick.start = start;
    pick.end = end;
    return pick;
}

QStringList leftLines()
{
    return {QStringLiteral("keep"), QStringLiteral("old"), QStringLiteral("tail"), QStringLiteral("gone")};
}

QStringList rightLines()
{
    return {QStringLiteral("keep"), QStringLiteral("new"), QStringLiteral("extra"), QStringLiteral("tail")};
}

void testContextQuiet()
{
    const QList<DiffRow> rows = sampleRows();
    CHECK(revertPicks(rows, 0, false, 0, 0, 0, 0, false).isEmpty());
    CHECK(revertPicks(rows, 3, false, 0, 0, 0, 0, false).isEmpty());
}

void testChangeBlock()
{
    const QList<RevertPick> block = revertPicks(sampleRows(), 1, false, 0, 0, 0, 0, false);
    CHECK(block.size() == 2);
    CHECK(block.at(0).row == 1 && block.at(1).row == 2);
    CHECK(block.at(0).entire && block.at(1).entire);
}

void testLoneDelete()
{
    const QList<RevertPick> lone = revertPicks(sampleRows(), 4, false, 0, 0, 0, 0, false);
    CHECK(lone.size() == 1 && lone.at(0).row == 4);
}

void testOneLine()
{
    const QList<RevertPick> one = revertPicks(sampleRows(), 2, true, 1, 0, 1, 3, false);
    CHECK(one.size() == 1 && one.at(0).row == 1);
    CHECK(one.at(0).entire);
}

void testSpan()
{
    const QList<RevertPick> span = revertPicks(sampleRows(), 1, true, 1, 1, 4, 4, true);
    CHECK(span.size() == 3);
    CHECK(span.at(0).row == 1 && span.at(2).row == 4);
    CHECK(!span.at(0).entire && span.at(1).entire);
}

void testFallback()
{
    CHECK(revertPicks(sampleRows(), 1, true, 0, 0, 0, 4, false).size() == 2);
}

void testRevertMod()
{
    const QStringList kept = revertLines(leftLines(), rightLines(), sampleRows(), {entire(1)});
    CHECK(kept.size() == 4);
    CHECK(kept.at(1) == QLatin1String("old") && kept.at(2) == QLatin1String("extra"));
}

void testRevertAll()
{
    const QStringList both = revertLines(leftLines(), rightLines(), sampleRows(), {entire(1), entire(2), entire(4)});
    CHECK(both.size() == 4);
    CHECK(both.at(1) == QLatin1String("old") && both.at(3) == QLatin1String("gone"));
}

void testWord()
{
    const DiffRow line = row(RowKind::Mod, 1, 1, QStringLiteral("keep old tail"), QStringLiteral("keep new tail"));
    const QStringList word = revertLines({line.leftText}, {line.rightText}, {line}, {slice(false, 5, 8)});
    CHECK(word == QStringList{line.leftText});
}

void testOneChange()
{
    const DiffRow pair = row(RowKind::Mod, 1, 1, QStringLiteral("a X c Y"), QStringLiteral("a Z c W"));
    const QStringList oneWord = revertLines({pair.leftText}, {pair.rightText}, {pair}, {slice(false, 2, 3)});
    CHECK(oneWord.size() == 1 && oneWord.at(0) == QLatin1String("a X c W"));
}

void testAddedSlice()
{
    const DiffRow added = row(RowKind::Add, 0, 1, QString(), QStringLiteral("hello extra"));
    const QStringList trimmed = revertLines({}, {added.rightText}, {added}, {slice(false, 5, 11)});
    CHECK(trimmed.size() == 1 && trimmed.at(0) == QLatin1String("hello"));
}

void testDeletedSlice()
{
    const DiffRow removed = row(RowKind::Del, 1, 0, QStringLiteral("hello extra"), QString());
    const QStringList restored = revertLines({removed.leftText}, {}, {removed}, {slice(true, 6, 11)});
    CHECK(restored.size() == 1 && restored.at(0) == QLatin1String("extra"));
}

void testTab()
{
    const QString leftLine = QStringLiteral("\thello");
    const QString rightLine = QStringLiteral("\thello!");
    const DiffRow line = row(RowKind::Mod, 1, 1, QStringLiteral("    hello"), QStringLiteral("    hello!"));
    RevertPick pick;
    pick.row = 0;
    pick.old = false;
    pick.start = 9;
    pick.end = 10;
    const QStringList reverted = revertLines({leftLine}, {rightLine}, {line}, {pick});
    CHECK(reverted.size() == 1 && reverted.at(0) == leftLine);
}

} // namespace

int revertTests()
{
    testContextQuiet();
    testChangeBlock();
    testLoneDelete();
    testOneLine();
    testSpan();
    testFallback();
    testRevertMod();
    testRevertAll();
    testWord();
    testOneChange();
    testAddedSlice();
    testDeletedSlice();
    testTab();
    return g_fails;
}

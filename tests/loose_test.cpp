// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffLoose.hpp"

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

DiffRow lineRow(RowKind kind, int left, int right)
{
    DiffRow row;
    row.kind = kind;
    row.leftNum = left;
    row.rightNum = right;
    return row;
}

QList<DiffRow> unevenChange()
{
    return {lineRow(RowKind::Context, 1, 1), lineRow(RowKind::Del, 2, 0), lineRow(RowKind::Del, 3, 0),
            lineRow(RowKind::Add, 0, 2), lineRow(RowKind::Context, 4, 3)};
}

int lineCount(const QList<SideStep> &steps)
{
    int count = 0;
    for (const SideStep &step : steps) {
        if (!step.fold)
            ++count;
    }
    return count;
}

void testLooseSides()
{
    const QList<DiffRow> rows = unevenChange();
    const QList<SideStep> left = sideSteps(rows, {}, true);
    const QList<SideStep> right = sideSteps(rows, {}, false);
    CHECK(lineCount(left) == 4);
    CHECK(lineCount(right) == 3);
    CHECK(left.at(1).row == 1);
    CHECK(right.at(1).row == 3);
    CHECK(left.last().row == 4);
    CHECK(right.last().row == 4);
}

bool hasFold(const QList<SideStep> &steps)
{
    for (const SideStep &step : steps) {
        if (step.fold)
            return true;
    }
    return false;
}

QList<DiffRow> foldRows()
{
    QList<DiffRow> rows;
    rows.push_back(lineRow(RowKind::Add, 0, 1));
    for (int line = 1; line <= 20; ++line)
        rows.push_back(lineRow(RowKind::Context, line, line + 1));
    rows.push_back(lineRow(RowKind::Del, 21, 0));
    return rows;
}

void checkFolded(const QList<SideStep> &steps)
{
    CHECK(!steps.isEmpty() && !steps.first().fold);
    CHECK(hasFold(steps));
    CHECK(lineCount(steps) < 21);
}

void testLooseKeepsFolds()
{
    const QList<DiffRow> rows = foldRows();
    checkFolded(sideSteps(rows, {}, true));
    checkFolded(sideSteps(rows, {}, false));
}

} // namespace

int looseTests()
{
    testLooseSides();
    testLooseKeepsFolds();
    return g_fails;
}

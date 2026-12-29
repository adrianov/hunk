// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffFold.hpp"
#include "DiffParse.hpp"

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

QList<DiffRow> rowsOf(const QString &kinds)
{
    QList<DiffRow> rows;
    for (const QChar kind : kinds) {
        DiffRow row;
        row.kind = kind == QLatin1Char('c') ? RowKind::Context : RowKind::Add;
        rows.push_back(row);
    }
    return rows;
}

void testFoldShort()
{
    CHECK(foldSpans(rowsOf(QStringLiteral("accccca")), {}).isEmpty());
}

void testFoldInside()
{
    const QString block = QStringLiteral("a") + QString(20, QLatin1Char('c')) + QStringLiteral("a");
    const QList<FoldSpan> spans = foldSpans(rowsOf(block), {});
    CHECK(spans.size() == 1);
    CHECK(spans.at(0).first == 4);
    CHECK(spans.at(0).last == 17);
}

void testFoldLead()
{
    const QList<FoldSpan> spans = foldSpans(rowsOf(QString(20, QLatin1Char('c')) + QStringLiteral("a")), {});
    CHECK(spans.size() == 1);
    CHECK(spans.at(0).first == 0);
    CHECK(spans.at(0).last == 16);
}

void testFoldBlock()
{
    testFoldInside();
    testFoldLead();
}

void testFoldMiddle()
{
    const int count = kFoldWide + 20;
    const QString pattern = QStringLiteral("a") + QString(count, QLatin1Char('c')) + QStringLiteral("a");
    const QList<FoldSpan> spans = foldSpans(rowsOf(pattern), {});
    CHECK(spans.size() == 1);
    CHECK(spans.at(0).first == 4);
    CHECK(spans.at(0).last == count - 3);
}

void testFoldEdge()
{
    const int count = kFoldWide + 20;
    const QList<FoldSpan> spans = foldSpans(rowsOf(QString(count, QLatin1Char('c')) + QStringLiteral("a")), {});
    CHECK(spans.size() == 1);
    CHECK(spans.at(0).first == 0);
    CHECK(spans.at(0).last == count - 4);
}

void testFoldOpen()
{
    const int count = kFoldWide + 20;
    const QString pattern = QStringLiteral("a") + QString(count, QLatin1Char('c')) + QStringLiteral("a");
    const QList<FoldSpan> spans = foldSpans(rowsOf(pattern), {10});
    CHECK(spans.size() == 2);
    CHECK(spans.at(0).last == 9);
    CHECK(spans.at(1).first == 11);
}

void testFoldPlain()
{
    CHECK(foldSpans(rowsOf(QString(30, QLatin1Char('c'))), {}).isEmpty());
}

DiffRow textRow(RowKind kind, const QString &text, bool gap)
{
    DiffRow row;
    row.kind = kind;
    row.gap = gap;
    row.leftNum = 1;
    row.rightNum = 1;
    row.leftText = text;
    row.rightText = text;
    return row;
}

QList<DiffRow> padRows(int count)
{
    QList<DiffRow> rows;
    for (int i = 0; i < count; ++i)
        rows.push_back(textRow(RowKind::Context, QStringLiteral("  pad %1").arg(i), true));
    return rows;
}

bool hiddenRow(const QList<FoldSpan> &spans, int row)
{
    for (const FoldSpan &span : spans) {
        if (row >= span.first && row <= span.last)
            return true;
    }
    return false;
}

void checkOpen(const QList<FoldSpan> &spans, int from, int to)
{
    for (int row = from; row <= to; ++row)
        CHECK(!hiddenRow(spans, row));
}

void addLines(QList<DiffRow> *rows, const QStringList &lines, const QString &change)
{
    for (const QString &line : lines) {
        const bool hit = line == change;
        rows->push_back(textRow(hit ? RowKind::Mod : RowKind::Context, line, !hit));
    }
}

QList<DiffRow> blockFile(const QStringList &lines, const QString &change)
{
    QList<DiffRow> rows = padRows(20);
    addLines(&rows, lines, change);
    rows.append(padRows(20));
    return rows;
}

void checkBlock(const QList<DiffRow> &rows, int from, int to)
{
    const QList<FoldSpan> spans = foldSpans(rows, {});
    checkOpen(spans, from, to);
    CHECK(hiddenRow(spans, 0));
    CHECK(hiddenRow(spans, rows.size() - 1));
}

void testFoldTable()
{
    const QStringList lines = {QStringLiteral("  # note records"),
                               QStringLiteral("  # kept with the table"),
                               QString(),
                               QStringLiteral("  create_table \"notes\" do |t|"),
                               QStringLiteral("    t.string \"c0\""),
                               QStringLiteral("    t.boolean \"ok\""),
                               QStringLiteral("    t.string \"tail\""),
                               QStringLiteral("  end")};
    checkBlock(blockFile(lines, QStringLiteral("    t.boolean \"ok\"")), 20, 19 + lines.size());
}

void testFoldMethod()
{
    const QStringList lines = {QStringLiteral("# helper"),     QStringLiteral("def foo"),
                               QStringLiteral("  a = 1"),      QStringLiteral("  if ready"),
                               QStringLiteral("    b = 2"),    QStringLiteral("    c = 3"),
                               QStringLiteral("    d = 4"),    QStringLiteral("  end"),
                               QStringLiteral("  e = 5"),      QStringLiteral("end")};
    checkBlock(blockFile(lines, QStringLiteral("    c = 3")), 20, 19 + lines.size());
}

void testFoldCall()
{
    const QStringList lines = {QStringLiteral("def foo"),
                               QStringLiteral("  result = bar.call("),
                               QStringLiteral("    name: name,"),
                               QStringLiteral("    count: count"),
                               QStringLiteral("  )"),
                               QStringLiteral("  result"),
                               QStringLiteral("end")};
    checkBlock(blockFile(lines, QStringLiteral("    count: count")), 20, 19 + lines.size());
}

void testFoldPlainChange()
{
    QList<DiffRow> rows = padRows(20);
    rows.push_back(textRow(RowKind::Mod, QStringLiteral("VALUE = 2"), false));
    rows.append(padRows(20));
    const QList<FoldSpan> spans = foldSpans(rows, {});
    CHECK(hiddenRow(spans, 0));
    CHECK(!hiddenRow(spans, 20));
}

void addCols(QStringList *lines)
{
    for (int col = 0; col < 8; ++col)
        *lines << QStringLiteral("    t.string \"c%1\"").arg(col);
}

void addTable(QStringList *lines, const QString &name)
{
    *lines << QStringLiteral("  create_table \"%1\", force: :cascade do |t|").arg(name);
    addCols(lines);
    *lines << QStringLiteral("  end") << QString();
}

void addTables(QStringList *lines, int from, int to)
{
    for (int table = from; table < to; ++table)
        addTable(lines, QStringLiteral("t%1").arg(table));
}

void addNote(QStringList *lines, bool changed)
{
    *lines << QStringLiteral("  # note records");
    *lines << QString();
    *lines << QStringLiteral("  create_table \"notes\", force: :cascade do |t|");
    addCols(lines);
    *lines << (changed ? QStringLiteral("    t.boolean \"ok\", default: false")
                       : QStringLiteral("    t.boolean \"ok\", default: true"));
    *lines << QStringLiteral("  end") << QString();
}

QStringList schemaLines(bool changed)
{
    QStringList lines{QStringLiteral("ActiveRecord::Schema.define do")};
    addTables(&lines, 0, 6);
    addNote(&lines, changed);
    addTables(&lines, 6, 10);
    lines << QStringLiteral("end");
    return lines;
}

QString schemaDiff(int line)
{
    return QStringLiteral("diff --git db/schema.rb db/schema.rb\n--- db/schema.rb\n+++ db/schema.rb\n"
                          "@@ -%1,3 +%1,3 @@\n"
                          "     t.string \"c7\"\n"
                          "-    t.boolean \"ok\", default: true\n"
                          "+    t.boolean \"ok\", default: false\n"
                          "  end\n")
        .arg(line);
}

void addWideTables(QStringList *lines)
{
    for (int table = 0; table < 30; ++table)
        addTable(lines, QStringLiteral("t%1").arg(table));
}

QList<DiffRow> wideRows(const QStringList &left, const QStringList &right)
{
    QList<DiffRow> rows;
    for (int i = 0; i < left.size(); ++i) {
        DiffRow row = textRow(left.at(i) == right.at(i) ? RowKind::Context : RowKind::Mod, right.at(i), false);
        row.leftText = left.at(i);
        rows.push_back(row);
    }
    return rows;
}

void checkWideFold(const QList<DiffRow> &rows, const QStringList &lines, int change)
{
    const QList<FoldSpan> spans = foldSpans(rows, {});
    CHECK(hiddenRow(spans, lines.indexOf(QStringLiteral("  create_table \"t2\", force: :cascade do |t|"))));
    checkOpen(spans, change - 2, change + 2);
}

void testFoldWideFile()
{
    QStringList left{QStringLiteral("Schema.define do")};
    addWideTables(&left);
    left << QStringLiteral("end");
    QStringList right = left;
    const int change = right.indexOf(QStringLiteral("  create_table \"t20\", force: :cascade do |t|")) + 2;
    right[change] = QStringLiteral("    t.string \"changed\"");
    checkWideFold(wideRows(left, right), right, change);
}

QList<DiffRow> plainRows(const QStringList &lines, const QString &change)
{
    QList<DiffRow> rows;
    for (int i = 0; i < 20; ++i)
        rows.push_back(textRow(RowKind::Context, QStringLiteral("pad %1").arg(i), false));
    for (const QString &line : lines)
        rows.push_back(textRow(line == change ? RowKind::Mod : RowKind::Context, line, false));
    for (int i = 0; i < 20; ++i)
        rows.push_back(textRow(RowKind::Context, QStringLiteral("tail %1").arg(i), false));
    return rows;
}

QList<DiffRow> markdownFoldRows()
{
    return plainRows(QStringLiteral("# Title\nintro\n## Do\n- keep\nmore\nstill\nagain\nonce\nand\nlast\n"
                                    "## Do not\n\n- first\n- second\n- changed\n- end\n## Shape\nafter")
                         .split(QLatin1Char('\n')),
                     QStringLiteral("- changed"));
}

void testFoldMarkdown()
{
    const QList<DiffRow> rows = markdownFoldRows();
    const QList<FoldSpan> spans = foldSpans(rows, {}, true);
    checkOpen(spans, 30, 35);
    CHECK(hiddenRow(spans, 22));
    CHECK(hiddenRow(foldSpans(rows, {}), 30));
}

void testFoldGapTable()
{
    const QStringList left = schemaLines(false);
    const QStringList right = schemaLines(true);
    FileDiff file = parseDiff(schemaDiff(left.indexOf(QStringLiteral("    t.boolean \"ok\", default: true")))).files.at(0);
    fillGaps(&file, left, right);
    const int comment = right.indexOf(QStringLiteral("  # note records"));
    checkBlock(file.rows, comment, comment + 12);
}

} // namespace

int foldTests()
{
    testFoldShort();
    testFoldBlock();
    testFoldMiddle();
    testFoldEdge();
    testFoldOpen();
    testFoldPlain();
    testFoldTable();
    testFoldMethod();
    testFoldCall();
    testFoldPlainChange();
    testFoldWideFile();
    testFoldGapTable();
    testFoldMarkdown();
    return g_fails;
}

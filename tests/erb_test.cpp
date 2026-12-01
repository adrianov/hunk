// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"
#include "Syntax.hpp"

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

DiffDoc colorFile(const QString &path, const QStringList &lines)
{
    FileDiff file;
    file.newPath = path;
    for (const QString &line : lines) {
        DiffRow row;
        row.rightText = line;
        file.rows.append(row);
    }
    DiffDoc doc;
    doc.files.append(file);
    highlightDoc(&doc);
    return doc;
}

DiffRow rowOf(const QString &path, const QString &line)
{
    return colorFile(path, {line}).files.at(0).rows.at(0);
}

bool has(const DiffRow &row, SynKind kind, const QString &expect)
{
    for (const SynSpan &span : row.rightSyn) {
        if (span.kind == kind && row.rightText.mid(span.start, span.end - span.start) == expect)
            return true;
    }
    return false;
}

void testErb()
{
    const DiffRow row = rowOf("app/views/body.html.erb", "<%= currency_format(volume) %>");
    CHECK(has(row, SynKind::Keyword, "<%="));
    CHECK(has(row, SynKind::Method, "currency_format"));
    CHECK(has(row, SynKind::Variable, "volume"));
    CHECK(has(row, SynKind::Keyword, "%>"));
    CHECK(has(rowOf("app/views/body.app", "<%# hide %>"), SynKind::Comment, " hide "));
}

void testErbLines()
{
    const QList<DiffRow> rows = colorFile("app/views/body.app", {"<%", "  value = ask_rate", "%>"}).files.at(0).rows;
    CHECK(has(rows.at(1), SynKind::Variable, "value"));
    CHECK(has(rows.at(1), SynKind::Variable, "ask_rate"));
    CHECK(has(rows.at(2), SynKind::Keyword, "%>"));
}

void testErbAttr()
{
    const DiffRow row = rowOf("app/views/body.html.erb", "<div class=\"<%= currency_format(x) %>\">");
    CHECK(has(row, SynKind::Method, "currency_format"));
    CHECK(has(row, SynKind::Variable, "x"));
    CHECK(has(row, SynKind::Keyword, "<%="));
}

void testErbRemark()
{
    const QList<DiffRow> rows =
        colorFile("app/views/body.app", {"<%# start", "  still hidden", "%>"}).files.at(0).rows;
    CHECK(has(rows.at(0), SynKind::Comment, " start"));
    CHECK(has(rows.at(1), SynKind::Comment, "  still hidden"));
    CHECK(has(rows.at(2), SynKind::Keyword, "%>"));
}

void testErbCall()
{
    CHECK(has(colorFile("app/views/notifiers/body.app",
                        {"<%= I18n.t(", "      volume: currency_format(volume, volume_precision),", "    ) %>"})
                  .files.at(0)
                  .rows.at(1),
              SynKind::Method, "currency_format"));
    const LangTune *tune = langTune(langFor(QStringLiteral("app/views/notifiers/body.app")));
    CHECK(tune != nullptr);
    CHECK(tuneKind(tune, SynKind::Method));
}

void testSlim()
{
    const DiffRow row = rowOf("app/views/body.html.slim", "= currency_format(volume)");
    CHECK(has(row, SynKind::Keyword, "="));
    CHECK(has(row, SynKind::Method, "currency_format"));
    CHECK(has(row, SynKind::Variable, "volume"));
    CHECK(has(rowOf("app/views/body.slim", "- if admin?"), SynKind::Keyword, "if"));
    CHECK(has(rowOf("app/views/body.slim", "/ note"), SynKind::Comment, "/ note"));
    CHECK(has(rowOf("app/views/body.slim", "p= currency_format(x)"), SynKind::Method, "currency_format"));
}

} // namespace

int erbTests()
{
    testErb();
    testErbLines();
    testErbAttr();
    testErbRemark();
    testErbCall();
    testSlim();
    return g_fails;
}

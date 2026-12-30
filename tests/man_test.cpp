// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "ManHtml.hpp"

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

void testManHead()
{
    const QString html = manHtml(QStringLiteral(".SH NAME\nls \\- list files\n"));
    CHECK(html.contains(QLatin1String("<h2")));
    CHECK(html.contains(QLatin1String("NAME")));
    CHECK(html.contains(QLatin1String("ls - list files")));
}

void testManFont()
{
    const QString html = manHtml(QStringLiteral(".B ls\n.I FILE\n\\fB-a\\fR\n"));
    CHECK(html.contains(QLatin1String("<b>ls</b>")));
    CHECK(html.contains(QLatin1String("<i>FILE</i>")));
    CHECK(html.contains(QLatin1String("<b>-a</b>")));
}

void testManTp()
{
    const QString html = manHtml(QStringLiteral(".SH OPTIONS\n.TP\n\\fB\\-a\\fR\nShow all files.\n"));
    CHECK(html.contains(QLatin1String("<dl>")) && html.contains(QLatin1String("</dl>")));
    CHECK(html.contains(QLatin1String("<b>-a</b>")) && html.contains(QLatin1String("Show all files.")));
}

void testManBlank()
{
    const QString html = manHtml(QStringLiteral("First passage.\n\nSecond passage.\n"));
    CHECK(html.contains(QLatin1String("First passage.</p>")));
    CHECK(html.contains(QLatin1String(">Second passage.")));
}

void testManIp()
{
    const QString html = manHtml(QStringLiteral(".IP \\fB\\-a\\fR\nShow all.\n.IP \\fB\\-l\\fR\nLong form.\n"));
    CHECK(html.count(QLatin1String("<dt")) == 2);
    CHECK(html.contains(QLatin1String("Show all.")) && html.contains(QLatin1String("Long form.")));
}

void testManFontParen()
{
    const QString html = manHtml(QStringLiteral("\\f(Bls\\fR\n"));
    CHECK(html.contains(QLatin1String("<b>ls</b>")));
    CHECK(!html.contains(QLatin1String("(B")));
}

} // namespace

int manTests()
{
    testManHead();
    testManFont();
    testManTp();
    testManBlank();
    testManIp();
    testManFontParen();
    return g_fails;
}

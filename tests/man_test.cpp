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
    const QString html = manHtml(QStringLiteral(".TH LS 1\n.SH NAME\nls \\- list files\n"));
    CHECK(html.contains(QLatin1String("NAME")));
    CHECK(html.contains(QLatin1String("ls - list files")));
    CHECK(html.contains(QLatin1String("data-sourcepos")));
}

void testManFont()
{
    const QString html = manHtml(QStringLiteral(".TH LS 1\n.B ls\n.I FILE\n\\fB-a\\fR\n"));
    CHECK(html.contains(QLatin1String("<b>")) && html.contains(QLatin1String("ls")));
    CHECK(html.contains(QLatin1String("<i>")) && html.contains(QLatin1String("FILE")));
    CHECK(html.contains(QLatin1String("-a")));
}

void testManTp()
{
    const QString html = manHtml(QStringLiteral(".TH LS 1\n.SH OPTIONS\n.TP\n\\fB\\-a\\fR\nShow all files.\n"));
    CHECK(html.contains(QLatin1String("<b>")) && html.contains(QLatin1String("-a")));
    CHECK(html.contains(QLatin1String("Show all files.")));
}

void testManBlank()
{
    const QString html = manHtml(QStringLiteral(".TH LS 1\n.SH NAME\nFirst passage.\n.PP\nSecond passage.\n"));
    CHECK(html.contains(QLatin1String("First passage.")));
    CHECK(html.contains(QLatin1String("Second passage.")));
    CHECK(html.count(QLatin1String("<p")) >= 2);
}

void testManIp()
{
    const QString html = manHtml(QStringLiteral(".TH LS 1\n.IP \\fB\\-a\\fR\nShow all.\n.IP \\fB\\-l\\fR\nLong form.\n"));
    CHECK(html.contains(QLatin1String("Show all.")) && html.contains(QLatin1String("Long form.")));
    CHECK(html.count(QLatin1String("Show all.")) == 1);
}

void testManBullet()
{
    const QString html = manHtml(QStringLiteral(".TH LS 1\n.TP\n\\(bu the right-hand side\nMore text.\n"));
    CHECK(html.contains(QLatin1String("&#x2022;")) || html.contains(QStringLiteral("•")));
    CHECK(!html.contains(QLatin1String("(bu")));
    CHECK(html.contains(QLatin1String("the right-hand side")));
}

void testManFontParen()
{
    const QString html = manHtml(QStringLiteral(".TH LS 1\n\\f(BIls\\fR\n"));
    CHECK(html.contains(QLatin1String("<b>")) && html.contains(QLatin1String("<i>")) && html.contains(QLatin1String("ls")));
    CHECK(!html.contains(QLatin1String("(BI")));
}

} // namespace

int manTests()
{
    testManHead();
    testManFont();
    testManTp();
    testManBlank();
    testManIp();
    testManBullet();
    testManFontParen();
    return g_fails;
}

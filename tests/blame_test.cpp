// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitBlame.hpp"

#include <QCoreApplication>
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

QString sampleBlame()
{
    return QStringLiteral(
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 1 1 2\n"
        "author JaneDoe\n"
        "author-mail <jane@example.com>\n"
        "author-time 1634745600\n"
        "author-tz +0000\n"
        "committer JaneDoe\n"
        "committer-mail <jane@example.com>\n"
        "committer-time 1634745600\n"
        "committer-tz +0000\n"
        "summary first\n"
        "filename src/a.cpp\n"
        "\tint a() {\n"
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 2 2\n"
        "\t  return 1;\n"
        "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb 3 3 1\n"
        "author JohnDoe\n"
        "author-mail <john@example.com>\n"
        "author-time 1615161600\n"
        "author-tz +0000\n"
        "committer JohnDoe\n"
        "committer-mail <john@example.com>\n"
        "committer-time 1615161600\n"
        "committer-tz +0000\n"
        "summary second\n"
        "filename src/a.cpp\n"
        "\t}\n");
}

void checkAuthors(const BlameFile &file)
{
    CHECK(file.lines.size() == 4);
    CHECK(file.lines.at(1).author == QLatin1String("JaneDoe"));
    CHECK(file.lines.at(2).author == QLatin1String("JaneDoe"));
    CHECK(file.lines.at(3).author == QLatin1String("JohnDoe"));
}

void checkNewest(const BlameFile &file)
{
    CHECK(file.newest == QLatin1String("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"));
    CHECK(file.lines.at(1).newest);
    CHECK(file.lines.at(1).label.contains(QLatin1String("JaneDoe *")));
}

void checkOlder(const BlameFile &file)
{
    CHECK(!file.lines.at(3).newest);
    CHECK(file.lines.at(3).label.contains(QLatin1String("JohnDoe")));
    CHECK(!file.lines.at(3).label.contains(QLatin1Char('*')));
}

void checkTones(const BlameFile &file)
{
    CHECK(file.lines.at(1).tone == file.lines.at(2).tone);
    CHECK(file.lines.at(1).tone != file.lines.at(3).tone);
}

void checkSummary(const BlameFile &file)
{
    CHECK(file.lines.at(1).summary == QLatin1String("first"));
    CHECK(file.lines.at(2).summary == QLatin1String("first"));
    CHECK(file.lines.at(3).summary == QLatin1String("second"));
}

void parseSample()
{
    BlameFile file = parseBlame(sampleBlame());
    fillBlameLabels(&file);
    checkAuthors(file);
    checkNewest(file);
    checkOlder(file);
    checkTones(file);
    checkSummary(file);
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    parseSample();
    if (g_fails)
        qCritical() << g_fails << "failures";
    Q_UNUSED(app);
    return g_fails;
}

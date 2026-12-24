// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "GitBlame.hpp"

#include <QCoreApplication>
#include <QDateTime>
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

void checkMail(const BlameFile &file)
{
    CHECK(file.lines.at(1).mail == QLatin1String("jane@example.com"));
    CHECK(file.lines.at(2).mail == QLatin1String("jane@example.com"));
    CHECK(file.lines.at(3).mail == QLatin1String("john@example.com"));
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

BlameFile interleaved()
{
    BlameFile file;
    file.lines.resize(5);
    file.lines[1].hash = QStringLiteral("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    file.lines[2].hash = QStringLiteral("bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
    file.lines[3].hash = QStringLiteral("cccccccccccccccccccccccccccccccccccccccc");
    file.lines[4].hash = file.lines.at(1).hash;
    fillBlameLabels(&file);
    return file;
}

void checkTones(const BlameFile &file)
{
    const BlameFile mixed = interleaved();
    CHECK(file.lines.at(1).tone == file.lines.at(2).tone);
    CHECK(file.lines.at(1).tone != file.lines.at(3).tone);
    CHECK(mixed.lines.at(1).tone == mixed.lines.at(4).tone);
    CHECK(mixed.lines.at(3).tone != mixed.lines.at(4).tone);
}

BlameLine datedLine(int offset)
{
    BlameLine line;
    line.hash = QStringLiteral("cccccccccccccccccccccccccccccccccccccccc");
    line.author = QStringLiteral("JaneDoe");
    line.time = QDateTime(QDate::currentDate().addDays(offset), QTime(12, 0)).toSecsSinceEpoch();
    return line;
}

void checkToday()
{
    CHECK(blameLabel(datedLine(0), false).startsWith(QLatin1String("Today ")));
}

void checkYesterday()
{
    CHECK(blameLabel(datedLine(-1), false).startsWith(QLatin1String("Yesterday ")));
}

void checkUncommittedMail()
{
    const BlameFile file = parseBlame(QStringLiteral(
        "0000000000000000000000000000000000000000 1 1 1\n"
        "author Not Committed Yet\n"
        "author-mail <not.committed.yet>\n"
        "author-time 1634745600\n"
        "summary local\n"
        "\tlocal\n"));
    CHECK(file.lines.at(1).author == QLatin1String("Not Committed Yet"));
    CHECK(file.lines.at(1).mail.isEmpty());
}

void checkExternalFile()
{
    const BlameFile file = parseBlame(QStringLiteral(
        "0000000000000000000000000000000000000000 1 1 1\n"
        "author External file (--contents)\n"
        "author-mail <external.file>\n"
        "author-time 1634745600\n"
        "summary stdin\n"
        "\tlocal\n"));
    CHECK(file.lines.at(1).author == QLatin1String("Not Committed Yet"));
    CHECK(file.lines.at(1).mail.isEmpty());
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
    checkMail(file);
    checkNewest(file);
    checkOlder(file);
    checkTones(file);
    checkSummary(file);
    checkUncommittedMail();
    checkExternalFile();
    checkToday();
    checkYesterday();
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

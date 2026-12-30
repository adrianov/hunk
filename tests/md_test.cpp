// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffWiki.hpp"
#include "MdEmbeds.hpp"
#include "Syntax.hpp"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QUrl>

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

bool hasText(const QList<SynSpan> &spans, SynKind kind, const QString &line, const QString &expect)
{
    for (const SynSpan &span : spans) {
        if (span.kind == kind && line.mid(span.start, span.end - span.start) == expect)
            return true;
    }
    return false;
}

DiffDoc colorFile(const QString &path, const QStringList &lines)
{
    FileDiff file;
    file.newPath = path;
    for (const QString &line : lines) {
        DiffRow row;
        row.rightText = line;
        row.leftText = line;
        file.rows.append(row);
    }
    DiffDoc doc;
    doc.files.append(file);
    highlightDoc(&doc);
    return doc;
}

void testMdHead()
{
    const DiffRow row = colorFile(QStringLiteral("README.md"), {QStringLiteral("# Hello")}).files.at(0).rows.at(0);
    CHECK(hasText(row.rightSyn, SynKind::Keyword, row.rightText, QStringLiteral("#")));
}

void testCursorRules()
{
    const DiffRow row = colorFile(QStringLiteral(".cursorrules"), {QStringLiteral("# Hello")}).files.at(0).rows.at(0);
    CHECK(hasText(row.rightSyn, SynKind::Keyword, row.rightText, QStringLiteral("#")));
}

void testMdc()
{
    const DiffRow row = colorFile(QStringLiteral("rule.mdc"), {QStringLiteral("# Hello")}).files.at(0).rows.at(0);
    CHECK(hasText(row.rightSyn, SynKind::Keyword, row.rightText, QStringLiteral("#")));
}

void testMdCode()
{
    const DiffRow row = colorFile(QStringLiteral("README.md"), {QStringLiteral("see `code`")}).files.at(0).rows.at(0);
    CHECK(hasText(row.rightSyn, SynKind::String, row.rightText, QStringLiteral("`code`")));
}

void testMdLink()
{
    const DiffRow row = colorFile(QStringLiteral("notes.md"), {QStringLiteral("[Hunk](https://example.com)")}).files.at(0).rows.at(0);
    CHECK(hasText(row.rightSyn, SynKind::Method, row.rightText, QStringLiteral("Hunk")));
    CHECK(hasText(row.rightSyn, SynKind::String, row.rightText, QStringLiteral("https://example.com")));
}

void testMdFence()
{
    const QList<DiffRow> rows = colorFile(QStringLiteral("doc.markdown"), {
        QStringLiteral("```"), QStringLiteral("int x;"), QStringLiteral("```")
    }).files.at(0).rows;
    CHECK(hasText(rows.at(0).rightSyn, SynKind::Keyword, rows.at(0).rightText, QStringLiteral("```")));
    CHECK(hasText(rows.at(2).rightSyn, SynKind::Keyword, rows.at(2).rightText, QStringLiteral("```")));
}

void testMdBlock()
{
    const DiffRow row = colorFile(QStringLiteral("doc.markdown"), {
        QStringLiteral("```"), QStringLiteral("int x;"), QStringLiteral("```")
    }).files.at(0).rows.at(1);
    CHECK(hasText(row.rightSyn, SynKind::String, row.rightText, QStringLiteral("int x;")));
    CHECK(!hasText(row.rightSyn, SynKind::Keyword, row.rightText, QStringLiteral("int")));
}

bool putFile(const QString &root, const char *rel, const char *text)
{
    const QString path = QDir(root).filePath(QLatin1String(rel));
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(text) >= 0;
}

void seedVault(const QString &root)
{
    putFile(root, "notes/Today.md", "Diary\n");
    putFile(root, "notes/Road Map.md", "Plans\n");
    putFile(root, "notes/Notes.md", "Ideas\n");
    putFile(root, "deep/Buried.md", "Deep\n");
    putFile(root, "Island.md", "Isle\n");
    putFile(root, "Island.png", "png");
    putFile(root, "stack/notes/Anywhere.md", "Far\n");
    putFile(root, "stack/notes/Anywhere.png", "png");
    putFile(root, "notes/Beside.png", "png");
    putFile(root, "Notes/Not An Image.md", "Text\n");
}

void testWikiTargetHit()
{
    const QString row = QStringLiteral("see [[Road Map]] and [[Note|alias]] plus [[Book#Chapter]]");
    const int plain = row.indexOf(QStringLiteral("[[Road Map]]"));
    CHECK(wikiTarget(row, plain) == QLatin1String("Road Map"));
    CHECK(wikiTarget(row, plain + 1) == QLatin1String("Road Map"));
}

void testWikiTargetMiss()
{
    const QString row = QStringLiteral("see [[Road Map]] and [[Note|alias]] plus [[Book#Chapter]]");
    const int plain = row.indexOf(QStringLiteral("[[Road Map]]"));
    CHECK(wikiTarget(row, plain - 1).isEmpty());
    CHECK(wikiTarget(row, plain + 12).isEmpty());
    CHECK(wikiTarget(QStringLiteral("plain text"), 2).isEmpty());
}

void testWikiTargetStrips()
{
    const QString row = QStringLiteral("see [[Road Map]] and [[Note|alias]] plus [[Book#Chapter]]");
    const int alias = row.indexOf(QStringLiteral("[[Note|alias]]"));
    CHECK(wikiTarget(row, alias + 4) == QLatin1String("Note"));
    const int head = row.indexOf(QStringLiteral("[[Book#Chapter]]"));
    CHECK(wikiTarget(row, head + 3) == QLatin1String("Book"));
}

void testWikiResolveDoc(const QString &root)
{
    const QString doc = QStringLiteral("notes/Today.md");
    CHECK(wikiResolve(root, doc, QStringLiteral("Road Map")) == QLatin1String("notes/Road Map.md"));
    CHECK(wikiResolve(root, doc, QStringLiteral("Notes")) == QLatin1String("notes/Notes.md"));
}

void testWikiResolveRoot(const QString &root)
{
    const QString doc = QStringLiteral("notes/Today.md");
    CHECK(wikiResolve(root, doc, QStringLiteral("deep/Buried")) == QLatin1String("deep/Buried.md"));
    CHECK(wikiResolve(root, doc, QStringLiteral("Island")) == QLatin1String("Island.md"));
    CHECK(wikiResolve(root, doc, QStringLiteral("Island.png")) == QLatin1String("Island.png"));
}

void testWikiResolveWalk(const QString &root)
{
    const QString doc = QStringLiteral("notes/Today.md");
    CHECK(wikiResolve(root, doc, QStringLiteral("Anywhere")) == QLatin1String("stack/notes/Anywhere.md"));
    CHECK(wikiResolve(root, doc, QStringLiteral("Missing")).isEmpty());
}

void testWikiVault()
{
    QTemporaryDir dir;
    const QString root = dir.path();
    seedVault(root);
    testWikiResolveDoc(root);
    testWikiResolveRoot(root);
    testWikiResolveWalk(root);
}

// The embed URL: the picture relative to the note, escaped like embedSrc.
QString embedUrl(const QString &root, const QString &dir, const QString &rel)
{
    QString url;
    const QString path = QDir(dir).relativeFilePath(QDir(root).filePath(rel));
    for (const QChar ch : path) {
        if (ch == QLatin1Char(' '))
            url += QStringLiteral("%20");
        else if (ch == QLatin1Char('('))
            url += QStringLiteral("%28");
        else if (ch == QLatin1Char(')'))
            url += QStringLiteral("%29");
        else if (ch == QLatin1Char('"'))
            url += QStringLiteral("%22");
        else
            url += ch;
    }
    return url;
}

void testEmbedPlain(const QStringList &lines)
{
    CHECK(lines.size() == 5);
    CHECK(lines.at(2) == QLatin1String("note ![[Road Map]] stays"));
    CHECK(lines.at(3) == QLatin1String("lost ![[Missing.png]] stays"));
}

void testEmbedBeside(const QStringList &lines, const QString &root, const QString &dir)
{
    const QString url = embedUrl(root, dir, "notes/Beside.png");
    CHECK(lines.at(0) == QStringLiteral("intro ![Beside.png](") + url + ") tail");
}

void testEmbedVault(const QStringList &lines, const QString &root, const QString &dir)
{
    const QString small = embedUrl(root, dir, "stack/notes/Anywhere.png");
    CHECK(lines.at(1) == QStringLiteral("pic ![Anywhere.png|small](") + small + ") here");
    CHECK(lines.at(4) == QStringLiteral("deep ![stack/notes/Anywhere.png](") + small + ") too");
}

void testEmbedMan(const QString &root, const QString &doc, const QString &dir)
{
    MdSide man;
    man.man = true;
    man.text = QStringLiteral("embed ![[Beside.png]] here");
    inlineEmbeds(&man, root, doc, dir);
    CHECK(man.text == QLatin1String("embed ![[Beside.png]] here"));
}

void testEmbeds(const QString &root)
{
    const QString doc = QStringLiteral("notes/Today.md");
    const QString dir = QDir(root).filePath(QStringLiteral("notes"));
    MdSide side;
    side.text = QStringLiteral("intro ![[Beside.png]] tail\n"
                               "pic ![[Anywhere.png|small]] here\n"
                               "note ![[Road Map]] stays\n"
                               "lost ![[Missing.png]] stays\n"
                               "deep ![[stack/notes/Anywhere.png]] too");
    side.marks = {2, 4};
    inlineEmbeds(&side, root, doc, dir);
    const QStringList lines = side.text.split(QLatin1Char('\n'));
    testEmbedPlain(lines);
    testEmbedBeside(lines, root, dir);
    testEmbedVault(lines, root, dir);
    CHECK(side.marks == QList<int>({2, 4}));
    testEmbedMan(root, doc, dir);
}

} // namespace

int mdTests()
{
    testMdHead();
    testCursorRules();
    testMdc();
    testMdCode();
    testMdLink();
    testMdFence();
    testMdBlock();
    testWikiTargetHit();
    testWikiTargetMiss();
    testWikiTargetStrips();
    testWikiVault();
    QTemporaryDir embedDir;
    const QString embedRoot = embedDir.path();
    seedVault(embedRoot);
    testEmbeds(embedRoot);
    return g_fails;
}

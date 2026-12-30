// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffDetail.hpp"
#include "DiffParse.hpp"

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

void testRenamed(const FileDiff &file)
{
    CHECK(file.title() == QStringLiteral("old.cpp → new.cpp"));
    CHECK(file.rows.size() == 3);
    CHECK(file.rows.at(0).kind == RowKind::Mod);
    CHECK(file.rows.at(0).leftText == QLatin1String("a"));
    CHECK(file.rows.at(0).rightText == QLatin1String("c"));
}

void testRenamedRest(const FileDiff &file)
{
    CHECK(file.rows.at(1).leftText == QLatin1String("b"));
    CHECK(file.rows.at(1).rightText == QLatin1String("d"));
    CHECK(file.rows.at(2).kind == RowKind::Context);
    CHECK(file.rows.at(2).leftNum == 10);
    CHECK(file.rows.at(2).rightText == QLatin1String("d"));
}

void testQuoted(const DiffDoc &doc)
{
    const FileDiff &file = doc.files.at(3);
    CHECK(file.path() == QLatin1String("my file.cpp"));
    CHECK(file.rows.size() == 1);
    CHECK(file.rows.at(0).kind == RowKind::Mod);
    CHECK(file.rows.at(0).leftNum == 2);
    CHECK(findLine(doc, QStringLiteral("my file.cpp"), false, 2).row == 0);
}

void testRenameTitle()
{
    FileDiff file;
    file.oldPath = QStringLiteral("lib/metrics/build.rb");
    file.newPath = QStringLiteral("lib/metrics/base.rb");
    CHECK(file.title() == QStringLiteral("lib/metrics/build.rb → base.rb"));
    CHECK(file.shortName() == QStringLiteral("build.rb → base.rb"));
}

FileDiff sampleLife()
{
    FileDiff file;
    file.createdBy = QStringLiteral("Ann");
    file.createdMail = QStringLiteral("ann@example.com");
    file.createdAt = 1609459200000;
    file.editedBy = QStringLiteral("Bob");
    file.editedMail = QStringLiteral("bob@example.com");
    file.editedAt = 1609545600000;
    return file;
}

void testLifeText()
{
    const QString text = sampleLife().lifeText();
    CHECK(text.contains(QLatin1String("Created by Ann <ann@example.com>")));
    CHECK(text.contains(QLatin1String("Modified by Bob <bob@example.com>")));
    CHECK(text.indexOf(QLatin1Char('\n')) > 0);
    CHECK(text.indexOf(QLatin1String("Modified by")) > text.indexOf(QLatin1Char('\n')));
}

void testLifeBare()
{
    FileDiff file;
    file.createdAt = 1609459200000;
    file.editedAt = 1609545600000;
    const QString text = file.lifeText();
    CHECK(text.contains(QLatin1String("Created ")));
    CHECK(text.contains(QLatin1String("Modified ")));
    CHECK(!text.contains(QLatin1String(" by ")));
}

void testLifeTip()
{
    const QString tip = sampleLife().lifeTip();
    CHECK(tip.contains(QLatin1Char('\n')));
    CHECK(tip.startsWith(QLatin1String("Created by Ann <ann@example.com>")));
    CHECK(tip.contains(QLatin1String("Modified by Bob <bob@example.com>")));
}

void testLifeWhen()
{
    CHECK(lifeWhen(0).isEmpty());
    CHECK(lifeDay(0).isEmpty());
    CHECK(lifeWhen(QDateTime::currentMSecsSinceEpoch()).startsWith(QLatin1String("Today ")));
}

void testLifeDays()
{
    CHECK(lifeDay(QDateTime::currentDateTime().addDays(-1).toMSecsSinceEpoch()) == QLatin1String("Yesterday"));
    CHECK(lifeWhen(QDateTime::currentDateTime().addDays(-1).toMSecsSinceEpoch())
              .startsWith(QLatin1String("Yesterday ")));
}

void testLifeOlder()
{
    CHECK(!lifeWhen(QDateTime::currentDateTime().addDays(-3).toMSecsSinceEpoch())
               .startsWith(QLatin1String("Today")));
    CHECK(!lifeWhen(QDateTime::currentDateTime().addDays(-3).toMSecsSinceEpoch())
               .startsWith(QLatin1String("Yesterday")));
}

DiffDoc splitRename()
{
    return parseDiff(QStringLiteral(R"(diff --git build.rb build.rb
deleted file mode 100644
--- build.rb
+++ /dev/null
@@ -1 +0,0 @@
-old
diff --git base.rb base.rb
new file mode 100644
--- /dev/null
+++ base.rb
@@ -0,0 +1 @@
+new
)"));
}

void testJoinRename()
{
    DiffDoc doc = splitRename();
    CHECK(joinRename(&doc, QStringLiteral("build.rb"), QStringLiteral("base.rb"), QStringLiteral(R"(diff --git build.rb base.rb
--- build.rb
+++ base.rb
@@ -1 +1 @@
-old
+new
)")));
    const FileDiff file = doc.files.value(0);
    CHECK(doc.files.size() == 1 && file.title() == QStringLiteral("build.rb → base.rb"));
    CHECK(!file.added && !file.removed && file.rows.size() == 1);
}

FileDiff samplePlain()
{
    return unchangedFile(QStringLiteral("lib/app.rb"), {QStringLiteral("def hi"), QStringLiteral("end")});
}

void testUnchangedFile()
{
    const FileDiff file = samplePlain();
    CHECK(file.adds == 0 && file.dels == 0 && file.plain && file.singlePane() && file.rows.size() == 2);
    CHECK(file.rows.at(0).kind == RowKind::Context);
    CHECK(file.rows.at(0).rightNum == 1);
    CHECK(file.rows.at(0).leftText == file.rows.at(0).rightText);
}

void testUnchangedRow()
{
    const FileDiff file = samplePlain();
    bool oldSide = true;
    CHECK(rowForLine(file, 2, &oldSide) == 1);
    CHECK(!oldSide);
    DiffDoc doc;
    doc.files.append(file);
    CHECK(fileNamed(doc, QStringLiteral("lib/app.rb")) == 0);
    CHECK(fileNamed(doc, QStringLiteral("missing.rb")) < 0);
}

void testDedent()
{
    CHECK(dedent(QStringLiteral("  # note\n  def hi\n\n    go\n  end")) == QStringLiteral("# note\ndef hi\n\n  go\nend"));
    CHECK(dedent(QStringLiteral("\tdef hi\n\t  go")) == QStringLiteral("def hi\n  go"));
}

void testNoteText()
{
    CHECK(noteText(QStringLiteral("  # Title\n  #\n  #\n  # ## Head\n  #\n  # body\n  #   - item"))
          == QStringLiteral("Title\n\n## Head\n\nbody\n  - item"));
    CHECK(noteText(QStringLiteral("// one\n/// two\n//! three")) == QStringLiteral("one\ntwo\nthree"));
    CHECK(noteText(QStringLiteral("#\n#\n")) == QString());
}

void testBinary(const FileDiff &file)
{
    CHECK(file.binary);
    CHECK(file.rows.isEmpty());
    CHECK(!file.singlePane());
    CHECK(unifiedDiff(file).contains(QLatin1String("Binary files differ")));
}

DiffDoc binaryDiff(const QString &body)
{
    return parseDiff(QStringLiteral("diff --git blob.bin blob.bin\n") + body);
}

void testNewBinary()
{
    const DiffDoc added = binaryDiff(QStringLiteral("new file mode 100644\n"
                                                    "Binary files /dev/null and blob.bin differ\n"));
    CHECK(added.files.size() == 1 && added.files.at(0).added && added.files.at(0).singlePane());
}

void testBareBinary()
{
    const DiffDoc bare = binaryDiff(QStringLiteral("Binary files /dev/null and blob.bin differ\n"));
    CHECK(bare.files.size() == 1 && bare.files.at(0).added && bare.files.at(0).singlePane());
}

void testGoneBinary()
{
    const DiffDoc gone = binaryDiff(QStringLiteral("Binary files blob.bin and /dev/null differ\n"));
    CHECK(gone.files.size() == 1 && gone.files.at(0).removed && !gone.files.at(0).singlePane());
}

void checkSpacedBinary(const QString &text, const QString &name, bool added, bool removed)
{
    const DiffDoc doc = parseDiff(text);
    CHECK(doc.files.size() == 1 && doc.files.at(0).path() == name);
    CHECK(doc.files.at(0).title() == name && doc.files.at(0).binary);
    CHECK(doc.files.at(0).added == added && doc.files.at(0).removed == removed);
}

void testSpacedBinary()
{
    checkSpacedBinary(QStringLiteral("diff --git clip one.bin clip one.bin\n"
                                     "deleted file mode 100644\n"
                                     "Binary files clip one.bin and /dev/null differ\n"),
                      QStringLiteral("clip one.bin"), false, true);
    checkSpacedBinary(QStringLiteral("diff --git clip one.bin clip one.bin\n"
                                     "new file mode 100644\n"
                                     "Binary files /dev/null and clip one.bin differ\n"),
                      QStringLiteral("clip one.bin"), true, false);
    checkSpacedBinary(QStringLiteral("diff --git clip one.bin clip one.bin\n"
                                     "Binary files clip one.bin and clip one.bin differ\n"),
                      QStringLiteral("clip one.bin"), false, false);
}

void testSpacedFolder()
{
    checkSpacedBinary(QStringLiteral("diff --git my dir/clip one.bin my dir/clip one.bin\n"
                                     "deleted file mode 100644\n"
                                     "Binary files my dir/clip one.bin and /dev/null differ\n"),
                      QStringLiteral("my dir/clip one.bin"), false, true);
}

void testSpacedMode()
{
    const DiffDoc mode = parseDiff(QStringLiteral("diff --git note one.txt note one.txt\n"
                                                  "old mode 100644\n"
                                                  "new mode 100755\n"));
    CHECK(mode.files.size() == 1 && mode.files.at(0).path() == QLatin1String("note one.txt"));
}

void testSpacedRename()
{
    const DiffDoc renamed = parseDiff(QStringLiteral("diff --git clip one.bin clip two.bin\n"
                                                     "similarity index 100%\n"
                                                     "rename from clip one.bin\n"
                                                     "rename to clip two.bin\n"));
    CHECK(renamed.files.size() == 1 && renamed.files.at(0).title() == QStringLiteral("clip one.bin → clip two.bin"));
}

QString packedLine(QChar fill)
{
    return QString(120, fill);
}

QString packedDiff()
{
    return QStringLiteral("diff --git app.js app.js\n--- app.js\n+++ app.js\n@@ -1 +1 @@\n-") + packedLine(QLatin1Char('a'))
        + QStringLiteral("\n+") + packedLine(QLatin1Char('b')) + QLatin1Char('\n');
}

QString packedCssDiff()
{
    return QStringLiteral("diff --git app.css app.css\n--- app.css\n+++ app.css\n@@ -1 +1 @@\n-")
        + packedLine(QLatin1Char('a')) + QStringLiteral("\n+") + packedLine(QLatin1Char('b')) + QLatin1Char('\n');
}

void checkPackedFile(const FileDiff &file)
{
    CHECK(file.packed && file.binary && file.rows.isEmpty());
}

void testPackedJs()
{
    const DiffDoc doc = parseDiff(packedDiff());
    CHECK(doc.files.size() == 1);
    checkPackedFile(doc.files.at(0));
    CHECK(!doc.files.at(0).singlePane());
}

void testReadableJs()
{
    const DiffDoc doc = parseDiff(QStringLiteral("diff --git app.js app.js\n--- app.js\n+++ app.js\n@@ -1 +1 @@\n"
                                                 "-var n = 1;\n+var n = 2;\n"));
    CHECK(doc.files.size() == 1 && !doc.files.at(0).binary && !doc.files.at(0).packed && doc.files.at(0).rows.size() == 1);
}

void testPackedCss()
{
    const DiffDoc doc = parseDiff(packedCssDiff());
    CHECK(doc.files.size() == 1);
    checkPackedFile(doc.files.at(0));
}

void testReadableCss()
{
    const DiffDoc doc = parseDiff(QStringLiteral("diff --git app.css app.css\n--- app.css\n+++ app.css\n@@ -1 +1 @@\n"
                                                 "-a { color: red; }\n+a { color: blue; }\n"));
    CHECK(doc.files.size() == 1 && !doc.files.at(0).binary && !doc.files.at(0).packed && doc.files.at(0).rows.size() == 1);
}

void checkPlainPacked(const QString &path)
{
    const FileDiff file = unchangedFile(path, {packedLine(QLatin1Char('x'))});
    CHECK(file.packed && file.binary && file.plain && file.rows.isEmpty() && file.singlePane());
}

void testPackedPlain()
{
    checkPlainPacked(QStringLiteral("app.js"));
    checkPlainPacked(QStringLiteral("app.css"));
    const FileDiff ruby = unchangedFile(QStringLiteral("app.rb"), {packedLine(QLatin1Char('x'))});
    CHECK(!ruby.binary && !ruby.packed && ruby.rows.size() == 1);
}

QString packedBody(QChar fill)
{
    return QString(1000, fill);
}

void checkBannerPlain(const QString &path)
{
    const FileDiff file = unchangedFile(path, {QStringLiteral("/*! lib */"), packedBody(QLatin1Char('x'))});
    CHECK(file.packed && file.rows.size() == 1);
    CHECK(file.rows.at(0).rightText == QLatin1String("/*! lib */"));
}

void testPackedBannerPlain()
{
    checkBannerPlain(QStringLiteral("lib.js"));
    checkBannerPlain(QStringLiteral("lib.css"));
}

QString bannerDiff()
{
    return QStringLiteral("diff --git lib.js lib.js\n--- lib.js\n+++ lib.js\n@@ -1,4 +1,4 @@\n /*!\n  lib\n */\n-")
        + packedBody(QLatin1Char('x')) + QStringLiteral("\n+") + packedBody(QLatin1Char('y')) + QLatin1Char('\n');
}

void testPackedBannerDiff()
{
    const DiffDoc doc = parseDiff(bannerDiff());
    CHECK(doc.files.size() == 1);
    CHECK(doc.files.at(0).packed);
    CHECK(doc.files.at(0).rows.size() == 3);
    CHECK(doc.files.at(0).rows.at(2).rightText == QLatin1String("*/"));
}

FileDiff namedFile(const QString &path)
{
    FileDiff file;
    file.newPath = path;
    return file;
}

void testNaturalName()
{
    CHECK(nameBefore(QStringLiteral("64x64"), QStringLiteral("256x256")));
    CHECK(nameBefore(QStringLiteral("icon_16.png"), QStringLiteral("icon_128.png")));
}

void testNaturalOrder()
{
    DiffDoc doc;
    doc.files << namedFile(QStringLiteral("icons/256x256/app.png")) << namedFile(QStringLiteral("icons/64x64/app.png"));
    CHECK(doc.files.at(listedOrder(doc).first()).folder() == QLatin1String("icons/64x64"));
}

void testUnifiedDiff(const FileDiff &file)
{
    const QString text = unifiedDiff(file);
    CHECK(text.contains(QLatin1String("diff --git src/a.cpp src/a.cpp")));
    CHECK(text.contains(QLatin1String("-    return 1;")) && text.contains(QLatin1String("+    return 2;")));
}

void testSplitHunks(const FileDiff &file)
{
    const QString text = unifiedDiff(file);
    CHECK(text.count(QStringLiteral("@@ -")) == 2);
    CHECK(text.contains(QLatin1String("@@ -1,2 +1,2 @@")));
    CHECK(text.contains(QLatin1String("@@ -10,1 +10,1 @@")));
}

void testFilesDiff(const DiffDoc &doc)
{
    const QString both = filesDiff(doc, {0, 2});
    CHECK(both.contains(QLatin1String("src/a.cpp")) && both.contains(doc.files.at(2).path()));
    CHECK(unifiedDiff(FileDiff()).isEmpty());
    testSplitHunks(doc.files.at(2));
}

} // namespace

DiffDoc sampleDoc();

int newBinaryTests()
{
    testNewBinary();
    testBareBinary();
    testGoneBinary();
    testSpacedBinary();
    testSpacedFolder();
    testSpacedMode();
    testSpacedRename();
    testPackedJs();
    testReadableJs();
    testPackedCss();
    testReadableCss();
    testPackedPlain();
    testPackedBannerPlain();
    testPackedBannerDiff();
    return g_fails;
}

int fileTests()
{
    const DiffDoc doc = sampleDoc();
    testRenamed(doc.files.at(2));
    testRenamedRest(doc.files.at(2));
    testQuoted(doc);
    testBinary(doc.files.at(4));
    testUnifiedDiff(doc.files.at(0));
    testFilesDiff(doc);
    testRenameTitle();
    testJoinRename();
    testUnchangedFile();
    testUnchangedRow();
    testDedent();
    return g_fails;
}

int orderTests()
{
    testNaturalName();
    testNaturalOrder();
    return g_fails;
}

int noteTests()
{
    testNoteText();
    return g_fails;
}

int lifeTextTests()
{
    testLifeText();
    testLifeBare();
    testLifeTip();
    testLifeWhen();
    testLifeDays();
    testLifeOlder();
    return g_fails;
}

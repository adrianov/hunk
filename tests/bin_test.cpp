// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "BinCaption.hpp"
#include "BinRead.hpp"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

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

bool putFile(const QString &root, const QString &path, const QByteArray &bytes)
{
    QFile file(QDir(root).filePath(path));
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

FileDiff addedBin(const QString &path)
{
    FileDiff file;
    file.newPath = path;
    file.added = true;
    file.binary = true;
    return file;
}

void testPdf(const QString &root)
{
    CHECK(putFile(root, "doc.pdf", QByteArray("%PDF-1.4\n1 0 obj<<>>endobj\ntrailer<<>>\n%%EOF\n")));
    const BinSides bins = readBins(addedBin(QStringLiteral("doc.pdf")), root, QString(), QString());
    CHECK(bins.right.kind.contains(QLatin1String("PDF")));
    CHECK(bins.right.bytes > 0);
}

void testZip(const QString &root)
{
    const QByteArray zip = QByteArray::fromHex(
        "504b0304140000000000007d9a5dac2a93d8020000000200000005000000612e7478746869"
        "504b01021403140000000000007d9a5dac2a93d80200000002000000050000000000000000000000800100000000612e747874"
        "504b0506000000000100010033000000250000000000");
    CHECK(putFile(root, "pack.zip", zip));
    const BinSides bins = readBins(addedBin(QStringLiteral("pack.zip")), root, QString(), QString());
    CHECK(bins.right.kind.contains(QLatin1String("Zip")) || bins.right.kind.contains(QLatin1String("zip")));
}

void testCaption()
{
    BinSide side;
    side.kind = QStringLiteral("PDF document, version 1.4");
    side.bytes = 2048;
    CHECK(binCaption(side).contains(QLatin1String("PDF document, version 1.4")));
    CHECK(!binSize(side.bytes).isEmpty());
    CHECK(binCaption(BinSide{}) == QLatin1String("Binary file"));
}

void testPicNote(const QString &path)
{
    FileDiff pic;
    pic.newPath = path;
    pic.added = true;
    pic.binary = true;
    CHECK(!binaryNote(pic));
}

void testNote()
{
    FileDiff blob = addedBin(QStringLiteral("blob.bin"));
    CHECK(binaryNote(blob) && blob.singlePane());
    testPicNote(QStringLiteral("shot.png"));
    testPicNote(QStringLiteral("shot.webp"));
    testPicNote(QStringLiteral("shot.avif"));
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    CHECK(dir.isValid());
    testPdf(dir.path());
    testZip(dir.path());
    testCaption();
    testNote();
    Q_UNUSED(app);
    return g_fails == 0 ? 0 : 1;
}

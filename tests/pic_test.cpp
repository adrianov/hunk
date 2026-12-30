// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicRead.hpp"

#include <QBuffer>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QLocale>
#include <QPainter>
#include <QPixmap>
#include <QStringList>
#include <QTemporaryDir>

namespace {

int g_fails = 0;
QStringList g_logs;

void check(bool ok, const char *text, int line)
{
    if (ok)
        return;
    qCritical() << "fail" << text << "at" << line;
    ++g_fails;
}

void takeLog(QtMsgType, const QMessageLogContext &ctx, const QString &text)
{
    g_logs.append(QString::fromUtf8(ctx.category) + QLatin1Char(' ') + text);
}

#define CHECK(cond) check(static_cast<bool>(cond), #cond, __LINE__)

QPixmap pixOf(int width, int height)
{
    QImage image(width, height, QImage::Format_RGB32);
    image.fill(Qt::white);
    QPixmap pix = QPixmap::fromImage(image);
    pix.setDevicePixelRatio(1);
    return pix;
}

PicSides onePic(int width, int height)
{
    PicSides pics;
    pics.right = pixOf(width, height);
    pics.rightPx = QSize(width, height);
    return pics;
}

PicSides pairPic()
{
    PicSides pics;
    pics.pair = true;
    pics.left = pixOf(200, 100);
    pics.right = pixOf(200, 80);
    pics.leftPx = QSize(200, 100);
    pics.rightPx = QSize(200, 80);
    return pics;
}

void testFitNew()
{
    const PicSides pics = onePic(200, 100);
    CHECK(picBandHeight(pics, 0, 100) == 50);
    CHECK(picBandHeight(pics, 50, 100) == 25);
}

void testFitPair()
{
    const PicSides pics = pairPic();
    CHECK(picBandHeight(pics, 50, 100) == 25);
}

void testFit()
{
    testFitNew();
    testFitPair();
}

void testFullSize()
{
    CHECK(picFullSize(onePic(200, 100)) == QSize(200, 100));
    CHECK(picFullSize(pairPic()) == QSize(200, 180));
    PicSides old;
    old.oldOnly = true;
    old.left = pixOf(40, 20);
    CHECK(picFullSize(old) == QSize(40, 20));
}

void testSmoothFit()
{
    QImage image(2, 1, QImage::Format_RGB32);
    image.setPixel(0, 0, qRgb(0, 0, 0));
    image.setPixel(1, 0, qRgb(255, 255, 255));
    PicSides pics;
    pics.right = QPixmap::fromImage(image);
    pics.right.setDevicePixelRatio(1);
    pics.rightPx = QSize(2, 1);
    QImage out(1, 1, QImage::Format_RGB32);
    out.fill(Qt::red);
    QPainter painter(&out);
    paintPicBand(&painter, QRect(0, 0, 1, 1), 0, pics);
    painter.end();
    const int gray = qRed(out.pixel(0, 0));
    CHECK(gray > 0 && gray < 255);
}

void testZoomOne()
{
    CHECK(picCanZoom(onePic(200, 100), 0, 100));
    CHECK(!picCanZoom(onePic(200, 100), 0, 200));
    CHECK(!picCanZoom(onePic(80, 40), 0, 100));
}

void testZoomPair()
{
    CHECK(picCanZoom(pairPic(), 50, 100));
    PicSides fit = pairPic();
    fit.left = pixOf(40, 20);
    fit.right = pixOf(40, 20);
    CHECK(!picCanZoom(fit, 50, 100));
}

void testZoomOld()
{
    PicSides old;
    old.oldOnly = true;
    old.left = pixOf(80, 40);
    CHECK(picCanZoom(old, 50, 100));
    CHECK(!picCanZoom(old, 80, 100));
}

QString sizedText(const QString &dims, qint64 bytes)
{
    return dims + QStringLiteral("  ") + QLocale::system().formattedDataSize(bytes);
}

void testByteInfo();

void testInfo()
{
    CHECK(picInfo(onePic(200, 100)) == QStringLiteral("200×100"));
    CHECK(picInfo(pairPic()) == QStringLiteral("200×100 → 200×80"));
    testByteInfo();
}

void testByteInfo()
{
    PicSides sized = onePic(360, 600);
    sized.rightBytes = 4300;
    CHECK(picInfo(sized) == sizedText(QStringLiteral("360×600"), 4300));
    PicSides pair = pairPic();
    pair.leftBytes = 300;
    pair.rightBytes = 4300;
    CHECK(picInfo(pair) == sizedText(QStringLiteral("200×100"), 300) + QStringLiteral(" → ")
                                + sizedText(QStringLiteral("200×80"), 4300));
}

bool putFile(const QString &root, const QString &path, const QByteArray &bytes)
{
    QFile file(QDir(root).filePath(path));
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

QByteArray jpegBytes()
{
    QImage image(2, 2, QImage::Format_RGB32);
    image.fill(Qt::red);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "JPEG");
    return bytes;
}

FileDiff addedPic(const QString &path)
{
    FileDiff file;
    file.newPath = path;
    file.added = true;
    file.binary = true;
    return file;
}

bool jpegWarned()
{
    for (const QString &line : g_logs) {
        if (line.contains(QLatin1String("JPEG datastream")))
            return true;
    }
    return false;
}

PicRaw quietPics(const QString &root)
{
    g_logs.clear();
    const QtMessageHandler previous = qInstallMessageHandler(takeLog);
    const PicRaw raw = readPics(addedPic(QStringLiteral("shot.jpg")), root, QString(), QString());
    qInstallMessageHandler(previous);
    return raw;
}

void testReadJpeg(const QString &root)
{
    CHECK(putFile(root, QStringLiteral("shot.jpg"), jpegBytes()));
    const PicRaw raw = readPics(addedPic(QStringLiteral("shot.jpg")), root, QString(), QString());
    CHECK(!raw.right.isNull());
    CHECK(raw.right.size() == QSize(2, 2));
}

void testBrokenJpeg(const QString &root)
{
    const QByteArray broken = QByteArray::fromHex(
        "ffd8ffe000104a46494600010101004800480000ffdb00430002010102010102"
        "02020202020202030503030303030604040305");
    CHECK(putFile(root, QStringLiteral("shot.jpg"), broken));
    const PicRaw raw = quietPics(root);
    CHECK(raw.right.isNull() && raw.rightBytes == broken.size());
    CHECK(!jpegWarned());
}

QByteArray webpBytes()
{
    return QByteArray::fromHex("5249464622000000574542505650384c160000002f014000000fb0fff31ff31f15140208808226a2ffe1");
}

QByteArray avifBytes()
{
    return QByteArray::fromHex(
        "00000020667479706176696600000000617669666d6966316d6961664d413142000000f96d657461000000000000002f68646c72"
        "0000000000000000706963740000000000000000000000005069637475726548616e646c6572000000000e7069746d00000000"
        "00010000001e696c6f63000000004400000100010000000100000121000000200000002869696e660000000000010000001a69"
        "6e6665020000000001000061763031436f6c6f72000000006a697072700000004b6970636f0000001469737065000000000000"
        "000200000002000000107069786900000000030808080000000c6176314381000c0000000013636f6c726e636c780002000200"
        "02000000001769706d61000000000000000100010401028304000000286d6461740a0900000000067ffcc02032131000c00000"
        "028000020352ede717f4f345a620");
}

QByteArray mif1AvifBytes()
{
    QByteArray bytes = avifBytes();
    bytes.replace(8, 4, "mif1");
    return bytes;
}

QByteArray svgBytes(const QByteArray &head)
{
    return head + "><rect width='100%' height='100%' fill='red'/></svg>";
}

void testKind(const QString &path)
{
    FileDiff file;
    file.newPath = path;
    CHECK(imageFile(file));
}

void testReadPic(const QString &root, const QString &path, const QByteArray &bytes, const QSize &size)
{
    CHECK(putFile(root, path, bytes));
    const PicRaw raw = readPics(addedPic(path), root, QString(), QString());
    CHECK(!raw.right.isNull());
    CHECK(raw.right.size() == size);
}

void testSvgSize(const QString &root, const QString &path, const QByteArray &bytes, int longer)
{
    CHECK(putFile(root, path, bytes));
    const PicRaw raw = readPics(addedPic(path), root, QString(), QString());
    CHECK(!raw.right.isNull());
    CHECK(qMax(raw.right.width(), raw.right.height()) == longer);
}

void testSvgInk(const QString &root, const QString &path, const QByteArray &bytes)
{
    CHECK(putFile(root, path, bytes));
    const PicRaw raw = readPics(addedPic(path), root, QString(), QString());
    CHECK(!raw.right.isNull());
    CHECK(qAlpha(raw.right.pixel(0, 0)) > 0);
}

void testDrawnKinds()
{
    testKind(QStringLiteral("shot.webp"));
    testKind(QStringLiteral("shot.avif"));
    testKind(QStringLiteral("icon.svg"));
}

void testDrawnReads(const QString &root)
{
    testReadPic(root, QStringLiteral("shot.webp"), webpBytes(), QSize(2, 2));
    testReadPic(root, QStringLiteral("shot.avif"), avifBytes(), QSize(2, 2));
    testReadPic(root, QStringLiteral("brand.avif"), mif1AvifBytes(), QSize(2, 2));
    testReadPic(root, QStringLiteral("wide.svg"),
                svgBytes("<svg xmlns='http://www.w3.org/2000/svg' width='400' height='200'"), QSize(400, 200));
}

QByteArray embedSvg()
{
    return QByteArrayLiteral(
        "<svg xmlns='http://www.w3.org/2000/svg' xmlns:xlink='http://www.w3.org/1999/xlink' width='8' height='8'>"
        "<rect width='8' height='8' fill='url(#p)'/><defs><pattern id='p' width='1' height='1'>"
        "<use xlink:href='#i'/></pattern>"
        "<image id='i' width='8' height='8' xlink:href='data:image/png;base64,"
        "iVBORw0KGgoAAAANSUhEUgAAAAIAAAACCAIAAAD91JpzAAAAEElEQVR4nGP4z8AARAwQCgAf7gP9i18U1AAAAABJRU5ErkJggg=='/>"
        "</defs></svg>");
}

void testDrawnSvgs(const QString &root)
{
    testSvgSize(root, QStringLiteral("icon.svg"),
                svgBytes("<svg xmlns='http://www.w3.org/2000/svg' width='24' height='24'"), 256);
    testSvgSize(root, QStringLiteral("box.svg"),
                svgBytes("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 16'"), 256);
    testSvgSize(root, QStringLiteral("embed.svg"), embedSvg(), 256);
    testSvgInk(root, QStringLiteral("embed.svg"), embedSvg());
}

void testDrawnPics(const QString &root)
{
    testDrawnKinds();
    testDrawnReads(root);
    testDrawnSvgs(root);
}

} // namespace

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    testFit();
    testFullSize();
    testSmoothFit();
    testZoomOne();
    testZoomPair();
    testZoomOld();
    testInfo();
    QTemporaryDir dir;
    CHECK(dir.isValid());
    testReadJpeg(dir.path());
    testBrokenJpeg(dir.path());
    testDrawnPics(dir.path());
    Q_UNUSED(app);
    return g_fails == 0 ? 0 : 1;
}

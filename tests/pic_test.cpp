// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PicRead.hpp"

#include <QDebug>
#include <QGuiApplication>
#include <QImage>
#include <QLocale>
#include <QPainter>
#include <QPixmap>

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

void testInfo()
{
    CHECK(picInfo(onePic(200, 100)) == QStringLiteral("200×100"));
    CHECK(picInfo(pairPic()) == QStringLiteral("200×100 → 200×80"));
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

} // namespace

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    testFitNew();
    testFitPair();
    testFullSize();
    testSmoothFit();
    testZoomOne();
    testZoomPair();
    testZoomOld();
    testInfo();
    testByteInfo();
    Q_UNUSED(app);
    return g_fails == 0 ? 0 : 1;
}

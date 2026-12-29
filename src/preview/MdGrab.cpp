// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MdGrab.hpp"

#include <QTimer>
#include <QWebEnginePage>
#include <QWebEngineView>

namespace {

constexpr int kShortView = 64;
constexpr int kTileHigh = 4096;
constexpr int kPollMs = 50;
constexpr int kMaxTries = 40;

QImage pageImage(QWebEngineView *view)
{
    QImage image = view->grab().toImage();
    image.setDevicePixelRatio(view->devicePixelRatioF());
    return image;
}

void copyTile(QImage *page, const QImage &tile, int y)
{
    const qreal dpr = page->devicePixelRatio();
    const int top = qRound(y * dpr);
    for (int row = 0; row < tile.height() && top + row < page->height(); ++row)
        memcpy(page->scanLine(top + row), tile.constScanLine(row), size_t(qMin(page->bytesPerLine(), tile.bytesPerLine())));
}

} // namespace

MdGrab::MdGrab(QObject *parent)
    : QObject(parent)
{
    m_view = new QWebEngineView;
    prepareMarkdown(m_view);
    m_view->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    m_view->setAttribute(Qt::WA_QuitOnClose, false);
    m_view->move(-4000, -4000);
    m_view->resize(320, kShortView);
    m_view->show();
    connect(m_view, &QWebEngineView::loadFinished, this, [this](bool) { measure(); });
}

MdGrab::~MdGrab()
{
    m_view->close();
    delete m_view;
}

void MdGrab::grab(const QString &key, const ReadText &text, int leftW, int rightW)
{
    if (m_busy && m_job.key == key)
        return;
    for (const Job &job : m_jobs) {
        if (job.key == key)
            return;
    }
    m_jobs.enqueue(Job{key, text, leftW, rightW});
    if (!m_busy)
        startNext();
}

void MdGrab::cancel()
{
    m_jobs.clear();
    m_busy = false;
    m_job = {};
}

void MdGrab::startNext()
{
    if (m_jobs.isEmpty()) {
        m_busy = false;
        return;
    }
    m_busy = true;
    m_job = m_jobs.dequeue();
    m_shot = {};
    m_left = m_job.text.pair || m_job.text.oldOnly;
    loadSide(m_left);
}

int MdGrab::sideWidth() const
{
    if (m_job.text.pair)
        return m_left ? m_job.leftW : m_job.rightW;
    return qMax(m_job.leftW, m_job.rightW);
}

const MdSide &MdGrab::sideText() const
{
    return m_left ? m_job.text.left : m_job.text.right;
}

void MdGrab::loadSide(bool left)
{
    m_left = left;
    m_high = 0;
    m_stable = 0;
    m_tries = 0;
    m_tileY = 0;
    m_page = {};
    m_view->resize(qMax(1, sideWidth()), kShortView);
    m_view->show();
    fillBrowser(m_view, sideText(), m_job.text.dir);
}

void MdGrab::measure()
{
    if (!m_busy)
        return;
    m_view->page()->runJavaScript(
        QStringLiteral("Math.ceil(Math.max(document.body.scrollHeight,document.documentElement.scrollHeight,document.body.offsetHeight))"),
        [this](const QVariant &high) { takeHigh(high.toInt()); });
}

void MdGrab::takeHigh(int high)
{
    if (!m_busy)
        return;
    if (high > m_high) {
        m_high = high;
        m_stable = 0;
    } else {
        ++m_stable;
    }
    ++m_tries;
    if (m_stable >= 2 || m_tries >= kMaxTries)
        resizeShot();
    else
        QTimer::singleShot(kPollMs, this, [this] { measure(); });
}

void MdGrab::startTiles(int high)
{
    const qreal dpr = m_view->devicePixelRatioF();
    m_page = QImage(qRound(sideWidth() * dpr), qRound(high * dpr), QImage::Format_RGB32);
    m_page.setDevicePixelRatio(dpr);
    m_page.fill(Qt::white);
    m_tileY = 0;
    m_view->resize(qMax(1, sideWidth()), kTileHigh);
}

void MdGrab::resizeShot()
{
    const int high = qMax(kShortView, m_high);
    if (high <= kTileHigh)
        m_view->resize(qMax(1, sideWidth()), high);
    else
        startTiles(high);
    QTimer::singleShot(80, this, [this] { takeShot(); });
}

void MdGrab::takeShot()
{
    if (!m_busy)
        return;
    if (m_page.isNull()) {
        (m_left ? m_shot.left : m_shot.right) = pageImage(m_view);
        finishSide();
        return;
    }
    m_view->page()->runJavaScript(QStringLiteral("window.scrollTo(0,%1)").arg(m_tileY), [this](const QVariant &) {
        QTimer::singleShot(60, this, [this] {
            copyTile(&m_page, pageImage(m_view), m_tileY);
            m_tileY += kTileHigh;
            if (m_tileY >= m_high) {
                (m_left ? m_shot.left : m_shot.right) = m_page;
                finishSide();
                return;
            }
            takeShot();
        });
    });
}

void MdGrab::finishSide()
{
    if (m_job.text.pair && m_left) {
        loadSide(false);
        return;
    }
    finishJob();
}

void MdGrab::finishJob()
{
    const QString key = m_job.key;
    const MdShot shot = m_shot;
    emit ready(key, shot);
    startNext();
    if (!m_busy)
        m_view->hide();
}

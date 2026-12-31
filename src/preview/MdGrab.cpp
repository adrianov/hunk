// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MdGrab.hpp"

#include <QPainter>
#include <QTimer>
#include <QWebEnginePage>
#include <QWebEngineSettings>
#include <QWebEngineView>

namespace {

constexpr int kShortView = 64;
constexpr int kTileHigh = 4096;
constexpr int kMaxTexture = 15000;
constexpr int kPollMs = 50;
// Text settles in a few polls; a big picture can lag for seconds, and cutting the
// wait early yields a short blank snapshot and a band that clips the note.
constexpr int kMaxTries = 120;

QImage pageImage(QWebEngineView *view)
{
    QImage image = view->grab().toImage();
    image.setDevicePixelRatio(view->devicePixelRatioF());
    return image;
}

void copyTile(QImage *page, const QImage &tile, int y)
{
    QPainter painter(page);
    painter.drawImage(QPoint(0, y), tile);
}

} // namespace

MdGrab::MdGrab(QObject *parent)
    : QObject(parent)
{
    m_view = new QWebEngineView;
    prepareMarkdown(m_view);
    m_view->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    m_view->setAttribute(Qt::WA_QuitOnClose, false);
    m_view->setAttribute(Qt::WA_DontShowOnScreen);
    m_view->resize(320, kShortView);
    m_view->show();
    connect(m_view, &QWebEngineView::loadFinished, this, [this](bool) { measure(); });
}

MdGrab::~MdGrab()
{
    m_view->close();
    delete m_view;
}

bool MdGrab::inputBusy() const
{
    return m_probe && m_probe();
}

// Poll ticks stretch while the user scrolls: the tiles and shots are not urgent,
// and every grab is a full-page raster that would land in the middle of a wheel
// repaint and read as a hitch.
void MdGrab::pollLater(int ms, void (MdGrab::*step)())
{
    QTimer::singleShot(inputBusy() ? qMax(ms, 120) : ms, this, [this, step] {
        if (m_busy)
            (this->*step)();
    });
}

void MdGrab::pollLater(int ms, std::function<void()> step)
{
    QTimer::singleShot(inputBusy() ? qMax(ms, 120) : ms, this, [this, step] {
        if (m_busy)
            step();
    });
}

bool MdGrab::queued(const QString &key) const
{
    if (m_busy && m_job.key == key)
        return true;
    for (const Job &job : m_jobs) {
        if (job.key == key)
            return true;
    }
    return false;
}

void MdGrab::grab(const QString &key, const ReadText &text, int leftW, int rightW)
{
    if (queued(key))
        return;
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
    m_busy = !m_jobs.isEmpty();
    if (!m_busy)
        return;
    m_job = m_jobs.dequeue();
    m_shot = {};
    m_left = m_job.text.pair || m_job.text.oldOnly;
    loadSide(m_left);
}

int MdGrab::tileHigh() const
{
    const qreal dpr = qMax(qreal(1), m_view->devicePixelRatioF());
    return qMax(kShortView, qMin(kTileHigh, int(kMaxTexture / dpr)));
}

int MdGrab::sideWidth() const
{
    return m_job.text.pair ? (m_left ? m_job.leftW : m_job.rightW) : qMax(m_job.leftW, m_job.rightW);
}

const MdSide &MdGrab::sideText() const
{
    return m_left ? m_job.text.left : m_job.text.right;
}

int MdGrab::viewWidth() const
{
    return qMax(1, sideWidth());
}

void MdGrab::loadSide(bool left)
{
    m_left = left;
    m_high = 0;
    m_stable = 0;
    m_tries = 0;
    m_tileY = 0;
    m_page = {};
    m_view->resize(viewWidth(), kShortView);
    m_view->show();
    // The page scripts (highlight and mermaid) must run while this document loads;
    // the setting has to be on before the page is created.
    m_view->settings()->setAttribute(QWebEngineSettings::JavascriptEnabled, true);
    fillBrowser(m_view, sideText(), m_job.text.dir);
}

void MdGrab::measure()
{
    if (!m_busy)
        return;
    // Inline pictures settle after the text; grabbing before they load yields a
    // short, mostly empty snapshot and a band that clips the note. Require the
    // height to be stable AND every image finished (complete also covers failures,
    // so a broken image cannot stall the loop past kMaxTries).
    m_view->page()->runJavaScript(QStringLiteral(
        "(function(){const i=Array.from(document.images);"
        "return [Math.ceil(Math.max(document.body.scrollHeight,document.documentElement.scrollHeight,"
        "document.body.offsetHeight)), i.every(x=>x.complete)];})()"),
        [this](const QVariant &result) {
            const QList<QVariant> parts = result.toList();
            takeHigh(parts.value(0).toInt(), parts.value(1).toBool());
        });
}

void MdGrab::takeHigh(int high, bool imagesDone)
{
    if (!m_busy)
        return;
    m_stable = high > m_high || !imagesDone ? 0 : m_stable + 1;
    m_high = qMax(m_high, high);
    ++m_tries;
    if (m_stable >= 2 || m_tries >= kMaxTries)
        resizeShot();
    else
        pollLater(kPollMs, &MdGrab::measure);
}

void MdGrab::startTiles(int high)
{
    const qreal dpr = m_view->devicePixelRatioF();
    m_page = QImage(qRound(sideWidth() * dpr), qRound(high * dpr), QImage::Format_RGB32);
    m_page.setDevicePixelRatio(dpr);
    m_page.fill(Qt::white);
    m_tileY = 0;
    m_view->resize(viewWidth(), tileHigh());
}

bool MdGrab::fitsShot(int high) const
{
    const qreal dpr = qMax(qreal(1), m_view->devicePixelRatioF());
    return high <= tileHigh() && high * dpr <= kMaxTexture;
}

void MdGrab::resizeShot()
{
    const int high = qMax(kShortView, m_high);
    if (fitsShot(high)) {
        m_view->resize(viewWidth(), high);
    } else {
        startTiles(high);
    }
    pollLater(80, &MdGrab::takeShot);
}

void MdGrab::keepTile(int scroll, int viewH)
{
    copyTile(&m_page, pageImage(m_view), scroll);
    if (scroll + viewH >= m_high) {
        (m_left ? m_shot.left : m_shot.right) = m_page;
        finishSide();
        return;
    }
    m_tileY = scroll + viewH;
    takeTile();
}

void MdGrab::takeTile()
{
    const int viewH = qMax(1, m_view->height());
    const int scroll = qMin(m_tileY, qMax(0, m_high - viewH));
    // Keep the frame as it sits before the scroll: the compositor hands the scrolled
    // frame over asynchronously, and a tile grabbed on a fixed timer can race that
    // delivery and copy the previous position, stitching voids and repeats into the page.
    const QImage before = pageImage(m_view);
    // The scroll check answers whether the page reached the tile's target: the
    // reported scrollHeight is rounded up while the real layout height is fractional,
    // so the page clamps the last tile's scroll up to a pixel short of the target and
    // that tile never reports the exact offset. A frame within a pixel of the target
    // still covers the tile; anything further back means the scroll has not applied
    // yet and the re-poll waits for it.
    m_view->page()->runJavaScript(QStringLiteral("window.scrollTo(0,%1); window.scrollY >= %1 - 1").arg(scroll),
                                  [this, scroll, viewH, before](const QVariant &result) {
        if (!result.toBool()) {
            QTimer::singleShot(15, this, [this] {
                if (m_busy)
                    takeTile();
            });
            return;
        }
        pollLater(50, [this, scroll, viewH, before] { awaitFrame(scroll, viewH, before, 0); });
    });
}

// Wait for the widget to show a frame other than the pre-scroll one, then copy.
// An unchanged frame is still fine when it already matches the tile's target
// region (uniform voids): pasting it would change nothing.
void MdGrab::awaitFrame(int scroll, int viewH, const QImage &before, int tries)
{
    if (!m_busy)
        return;
    const QImage now = pageImage(m_view);
    const qreal dpr = qMax(qreal(1), m_page.devicePixelRatio());
    const QRect target(0, qRound(scroll * dpr), m_page.width(), qRound(viewH * dpr));
    if (now != before || m_page.copy(target) == now || tries >= 40) {
        keepTile(scroll, viewH);
        return;
    }
    QTimer::singleShot(inputBusy() ? 120 : 50, this, [this, scroll, viewH, before, tries] {
        awaitFrame(scroll, viewH, before, tries + 1);
    });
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
    takeTile();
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
    m_view->setVisible(m_busy);
    // The rendered page needs no scripts once its shot exists: highlight and mermaid
    // ran while it loaded, and nothing may execute in the view between jobs. A new
    // job re-enables before it loads. The live views cannot do this: their scrollTo
    // placements are imperative JavaScript, and re-enabling takes effect hundreds of
    // milliseconds late, so the pages would follow the band with stale slices.
    if (!m_busy)
        m_view->settings()->setAttribute(QWebEngineSettings::JavascriptEnabled, false);
}

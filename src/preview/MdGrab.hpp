// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "MdRead.hpp"

#include <QImage>
#include <QObject>
#include <QQueue>
#include <QString>

#include <functional>

class QWebEngineView;

// One rendered markdown file, old side and new side.
struct MdShot {
    QImage left;
    QImage right;
};

// Draws markdown in a hidden browser and returns the page as images.
class MdGrab : public QObject {
    Q_OBJECT
public:
    explicit MdGrab(QObject *parent = nullptr);
    ~MdGrab() override;

    void grab(const QString &key, const ReadText &text, int leftW, int rightW);
    void cancel();

    // While the user is scrolling, Chromium raster competes with the wheel paints and
    // the view stutters; the pipeline defers its poll ticks until the burst rests.
    void setBusyProbe(std::function<bool()> probe) { m_probe = std::move(probe); }

signals:
    void ready(const QString &key, const MdShot &shot);

private:
    struct Job {
        QString key;
        ReadText text;
        int leftW = 0;
        int rightW = 0;
    };

    void startNext();
    void loadSide(bool left);
    void measure();
    void takeHigh(int high, bool imagesDone);
    void startTiles(int high);
    void resizeShot();
    void takeShot();
    void takeTile();
    void awaitFrame(int scroll, int viewH, const QImage &before, int tries);
    void keepTile(int scroll, int viewH);
    void finishSide();
    void finishJob();
    void pollLater(int ms, void (MdGrab::*step)());
    void pollLater(int ms, std::function<void()> step);
    bool inputBusy() const;
    int sideWidth() const;
    int viewWidth() const;
    bool queued(const QString &key) const;
    int tileHigh() const;
    bool fitsShot(int high) const;
    const MdSide &sideText() const;

    QWebEngineView *m_view = nullptr;
    QQueue<Job> m_jobs;
    Job m_job;
    MdShot m_shot;
    QImage m_page;
    bool m_busy = false;
    bool m_left = true;
    int m_high = 0;
    int m_stable = 0;
    int m_tries = 0;
    int m_tileY = 0;
    std::function<bool()> m_probe;
};

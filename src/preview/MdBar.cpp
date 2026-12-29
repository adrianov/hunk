// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MdView.hpp"

#include "DiffCanvas.hpp"
#include "DiffColors.hpp"
#include "DiffNote.hpp"

#include <QCoreApplication>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSizePolicy>
#include <QWheelEvent>

#include <functional>

namespace {

int lifeSpan(const QFont &font, const FileDiff &file)
{
    QFont note = font;
    note.setBold(false);
    const QFontMetrics metrics(note);
    const int who = qMax(metrics.horizontalAdvance(file.createdBy), metrics.horizontalAdvance(file.editedBy));
    const int when = qMax(metrics.horizontalAdvance(lifeWhen(file.createdAt)), metrics.horizontalAdvance(lifeWhen(file.editedAt)));
    const int width = who + when;
    return width > 0 ? width + 28 : 0;
}

class MdBar : public QWidget {
public:
    explicit MdBar(DiffCanvas *canvas, QWidget *parent)
        : QWidget(parent)
        , m_canvas(canvas)
    {
        setMouseTracking(true);
    }

    std::function<void()> review;
    QString label = QStringLiteral("Mark as Reviewed");
    QWidget *gap = nullptr;
    QLabel *counts = nullptr;

    void setFile(const FileDiff &file)
    {
        m_file = file;
        QFont head = font();
        head.setBold(true);
        gap->setFixedWidth(lifeSpan(head, m_file));
        gap->setToolTip(m_file.lifeTip());
        if (layout())
            layout()->activate();
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), kHeaderBg);
        painter.fillRect(0, 0, 3, height(), kAccent);
        painter.setPen(kLine);
        painter.drawLine(0, height() - 1, width(), height() - 1);
        paintReviewCheck(&painter, checkRect(), m_hot, false, kText);
        paintLife(painter);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && checkRect().contains(event->position().toPoint()) && review)
            review();
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        const bool hot = checkRect().contains(event->position().toPoint());
        if (hot == m_hot)
            return;
        m_hot = hot;
        setCursor(hot ? Qt::PointingHandCursor : Qt::ArrowCursor);
        setToolTip(hot ? label : QString());
        update();
    }

    void leaveEvent(QEvent *) override
    {
        m_hot = false;
        unsetCursor();
        setToolTip(QString());
        update();
    }

    void wheelEvent(QWheelEvent *event) override
    {
        QCoreApplication::sendEvent(m_canvas->viewport(), event);
    }

private:
    QRect checkRect() const
    {
        return QRect(10, (height() - 22) / 2, 22, 22);
    }

    void paintLife(QPainter &painter)
    {
        QFont head = font();
        head.setBold(true);
        drawLife(painter, rect(), head, m_file, width() - counts->x());
    }

    DiffCanvas *m_canvas;
    FileDiff m_file;
    bool m_hot = false;
};

QPushButton *modeButton(const QString &text, const QString &tip, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setToolTip(tip);
    button->setFixedHeight(24);
    return button;
}

QWidget *placeBar(MdBar *bar, int height, QLabel *title, QLabel *counts, QPushButton *source, QPushButton *rendered)
{
    bar->counts = counts;
    QFont font = title->font();
    font.setBold(true);
    title->setFont(font);
    counts->setTextFormat(Qt::RichText);
    bar->setFixedHeight(height);
    auto *gap = new QWidget(bar);
    auto *lay = new QHBoxLayout(bar);
    lay->setContentsMargins(40, 0, 8, 0);
    lay->setSpacing(6);
    lay->addWidget(title, 1);
    lay->addWidget(gap);
    lay->addWidget(counts);
    lay->addWidget(source);
    lay->addWidget(rendered);
    source->setChecked(true);
    bar->hide();
    return gap;
}

} // namespace

void MdView::setMarkTip(const QString &tip)
{
    static_cast<MdBar *>(m_bar)->label = tip;
}

void MdView::setBarFile(const FileDiff &file)
{
    static_cast<MdBar *>(m_bar)->setFile(file);
}

void MdView::buildBar()
{
    auto *bar = new MdBar(m_canvas, this);
    bar->review = [this] {
        m_canvas->markReviewed(m_file);
    };
    m_bar = bar;
    m_bar->setAttribute(Qt::WA_OpaquePaintEvent);
    m_title = new QLabel(m_bar);
    m_title->setMinimumWidth(0);
    m_title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_counts = new QLabel(m_bar);
    m_source = modeButton(QStringLiteral("Source"), QStringLiteral("Show the diff"), m_bar);
    m_rendered = modeButton(QStringLiteral("Rendered"), QStringLiteral("Show the rendered document"), m_bar);
    bar->gap = placeBar(bar, m_canvas->headerHeight(), m_title, m_counts, m_source, m_rendered);
}

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MdView.hpp"

#include "DiffCanvas.hpp"
#include "MdRead.hpp"

#include <QCoreApplication>
#include <QEvent>
#include <QWebEnginePage>
#include <QWebEngineView>
#include <QWheelEvent>

QWebEngineView *MdView::docView(int file, bool left)
{
    QHash<int, QWebEngineView *> &docs = left ? m_leftDocs : m_rightDocs;
    if (QWebEngineView *view = docs.value(file))
        return view;
    auto *view = new QWebEngineView(m_canvas->viewport());
    prepareMarkdown(view);
    view->setProperty("mdFile", -1);
    view->installEventFilter(this);
    connect(view->page(), &QWebEnginePage::contentsSizeChanged, this, [this, file] { takeDocHigh(file); });
    connect(view, &QWebEngineView::loadFinished, this, [this, view, file] {
        if (QWidget *proxy = view->focusProxy())
            proxy->installEventFilter(this);
        takeDocHigh(file);
    });
    docs.insert(file, view);
    return view;
}

void MdView::fillDoc(QWebEngineView *view, int file, bool left)
{
    if (!m_doc || file < 0 || file >= m_doc->files.size())
        return;
    if (view->property("mdFile").toInt() == file && view->property("mdRoot").toString() == m_root)
        return;
    const ReadText text = readFile(m_doc->files.at(file), m_root);
    fillBrowser(view, left ? text.left : text.right, text.dir);
    view->setProperty("mdFile", file);
    view->setProperty("mdRoot", m_root);
}

void MdView::takeDocHigh(int file)
{
    const auto measure = [this, file](QWebEngineView *view) {
        if (!view)
            return;
        view->page()->runJavaScript(
            QStringLiteral("Math.ceil(Math.max(document.body.scrollHeight,document.documentElement.scrollHeight))"),
            [this, file](const QVariant &high) {
                if (high.toInt() > 0)
                    m_canvas->setRenderedHigh(file, high.toInt());
            });
    };
    measure(m_leftDocs.value(file));
    measure(m_rightDocs.value(file));
}

void MdView::fitDoc(QWebEngineView *view, const QRect &pane)
{
    const QRect shown = pane.intersected(m_canvas->viewport()->rect());
    view->setGeometry(shown);
    view->page()->runJavaScript(QStringLiteral("window.scrollTo(0,%1)").arg(qMax(0, -pane.y())));
    view->show();
    view->raise();
}

void MdView::dropDocs()
{
    const auto drop = [](QHash<int, QWebEngineView *> *docs) {
        for (QWebEngineView *view : *docs)
            view->deleteLater();
        docs->clear();
    };
    drop(&m_leftDocs);
    drop(&m_rightDocs);
}

void MdView::placeSide(int file, bool left, const QRect &view)
{
    QRect pane;
    QWebEngineView *doc = (left ? m_leftDocs : m_rightDocs).value(file);
    if (!m_canvas->renderedPane(file, left, &pane) || !pane.intersects(view)) {
        if (doc)
            doc->hide();
        return;
    }
    doc = docView(file, left);
    fillDoc(doc, file, left);
    fitDoc(doc, pane);
}

void MdView::placeDocs()
{
    if (m_placing || !m_on || !m_doc)
        return;
    m_placing = true;
    const QRect view = m_canvas->viewport()->rect();
    for (int file = 0; file < m_doc->files.size(); ++file) {
        placeSide(file, true, view);
        placeSide(file, false, view);
    }
    m_placing = false;
}

bool MdView::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_canvas->viewport() && event->type() == QEvent::Resize)
        placeDocs();
    if (event->type() == QEvent::Wheel && watched != m_canvas->viewport()) {
        QCoreApplication::sendEvent(m_canvas->viewport(), event);
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

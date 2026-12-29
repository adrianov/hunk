// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "BlameMark.hpp"

#include "DiffColors.hpp"

#include <QFontDatabase>
#include <QFontInfo>
#include <QFrame>
#include <QRegularExpression>
#include <QScrollBar>
#include <QTextBrowser>

namespace {

int fontPx(const QFont &font)
{
    const int px = QFontInfo(font).pixelSize();
    return px > 0 ? px : 12;
}

// GitHub heading weight, VS Code hover margins, Qlementine body and H5 sizes.
QString blameCss(const QFont &font)
{
    const int body = fontPx(font);
    return QStringLiteral(
               "body { color: %1; }"
               "h1,h2 { font-size: %2px; font-weight: 600; margin-top: 12px; margin-bottom: 4px; }"
               "h3,h4,h5,h6 { font-size: %3px; font-weight: 600; margin-top: 8px; margin-bottom: 4px; }"
               "p { margin-top: 0px; margin-bottom: 8px; line-height: 150%; }"
               "ul,ol { margin-top: 0px; margin-bottom: 8px; -qt-list-indent: 1; }"
               "li { margin-top: 2px; margin-bottom: 2px; line-height: 150%; }"
               "a { color: %4; text-decoration: none; }"
               "code,pre,tt { font-family: '%5'; }"
               "blockquote { margin-left: 8px; color: %6; }")
        .arg(kText.name(), QString::number(body + 2), QString::number(body), kAccent.name(),
             QFontDatabase::systemFont(QFontDatabase::FixedFont).family(), kMuted.name());
}

void fillMarkdown(QTextBrowser *text, const QString &message)
{
    const QString css = blameCss(text->font());
    text->document()->setDefaultStyleSheet(css);
    text->setMarkdown(message);
    QString html = text->document()->toHtml();
    html.remove(QRegularExpression(QStringLiteral(" style=\"[^\"]*\"")));
    text->document()->setDefaultStyleSheet(css);
    text->document()->setDocumentMargin(0);
    text->setHtml(html);
}

int messageHigh(QTextBrowser *text, int wide)
{
    text->document()->setTextWidth(wide);
    return qCeil(text->document()->size().height());
}

void fitBlameText(QTextBrowser *text, int wide, int high)
{
    int textH = messageHigh(text, wide);
    if (textH > high)
        textH = messageHigh(text, wide - text->verticalScrollBar()->sizeHint().width());
    text->setFixedSize(wide, qMin(textH, high));
    text->verticalScrollBar()->setValue(0);
}

} // namespace

QTextBrowser *blameBrowser(QWidget *parent)
{
    auto *text = new QTextBrowser(parent);
    text->setFrameShape(QFrame::NoFrame);
    text->setReadOnly(true);
    text->setOpenExternalLinks(true);
    text->setFocusPolicy(Qt::WheelFocus);
    text->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    text->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    text->setStyleSheet(QStringLiteral("QTextBrowser { background: transparent; border: none; }"));
    text->viewport()->setAutoFillBackground(false);
    text->document()->setDocumentMargin(0);
    return text;
}

QFrame *blameRule(QWidget *parent)
{
    auto *rule = new QFrame(parent);
    rule->setFrameShape(QFrame::HLine);
    rule->setFixedHeight(1);
    rule->setStyleSheet(QStringLiteral("background: %1; border: none;").arg(kLine.name()));
    return rule;
}

void showBlameMarkdown(QTextBrowser *text, QFrame *rule, const QString &message, int wide, int high)
{
    const bool show = !message.isEmpty();
    text->setVisible(show);
    rule->setVisible(show);
    rule->setStyleSheet(QStringLiteral("background: %1; border: none;").arg(kLine.name()));
    if (!show) {
        text->setFixedSize(wide, 0);
        return;
    }
    fillMarkdown(text, message);
    fitBlameText(text, wide, high);
}

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "BlameMark.hpp"

#include "DiffColors.hpp"

#include <QScrollBar>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QVector>

namespace {

int blockGap(const QTextBlock &block)
{
    const auto prev = block.previous();
    if (!prev.isValid())
        return 0;
    if (block.textList() && prev.textList() == block.textList())
        return 2;
    if (block.blockFormat().nonBreakableLines() && prev.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage))
        return 0;
    if (block.blockFormat().headingLevel())
        return 12;
    return prev.blockFormat().headingLevel() ? 4 : 8;
}

// Qt scales Markdown headings up to twice the body size. Use weight and space instead.
void styleTitle(QTextCursor cursor)
{
    QTextCharFormat title;
    title.setProperty(QTextFormat::FontSizeAdjustment, 0);
    title.setFontWeight(QFont::DemiBold);
    cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    cursor.mergeCharFormat(title);
}

void styleBlock(const QTextBlock &block)
{
    QTextCursor cursor(block);
    auto format = block.blockFormat();
    const bool subject = !block.position() && !block.textList() && !format.nonBreakableLines();
    format.setTopMargin(blockGap(block));
    format.setLineHeight(125, QTextBlockFormat::ProportionalHeight);
    format.setNonBreakableLines(false);
    cursor.setBlockFormat(format);
    if (format.headingLevel() || subject)
        styleTitle(cursor);
}

struct LinkBit {
    int start = 0;
    int end = 0;
    QString href;
};

void takeLink(QVector<LinkBit> *links, const QTextFragment &frag)
{
    const QString href = frag.charFormat().anchorHref();
    if (!frag.charFormat().isAnchor() || href.isEmpty())
        return;
    if (!links->isEmpty() && links->last().href == href && links->last().end == frag.position()) {
        links->last().end = frag.position() + frag.length();
        return;
    }
    links->push_back({frag.position(), frag.position() + frag.length(), href});
}

void styleLink(QTextDocument *doc, const LinkBit &link)
{
    QTextCursor cursor(doc);
    cursor.setPosition(link.start);
    cursor.setPosition(link.end, QTextCursor::KeepAnchor);
    QTextCharFormat ink;
    ink.setForeground(kFile);
    cursor.mergeCharFormat(ink);
    if (cursor.selectedText() == link.href)
        return;
    cursor.clearSelection();
    ink.setForeground(kMuted);
    cursor.insertText(QStringLiteral(" (") + link.href + QLatin1Char(')'), ink);
}

void fillMessage(QTextDocument *doc, const QString &message)
{
    doc->setLayoutEnabled(false);
    doc->setMarkdown(message);
    QVector<LinkBit> links;
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        styleBlock(block);
        for (auto it = block.begin(); !it.atEnd(); ++it)
            takeLink(&links, it.fragment());
    }
    for (auto it = links.crbegin(); it != links.crend(); ++it)
        styleLink(doc, *it);
    doc->setLayoutEnabled(true);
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
    text->document()->setIndentWidth(20);
    text->document()->setDocumentMargin(0);
    return text;
}

void showBlameMarkdown(QTextBrowser *text, const QString &message, int wide, int high)
{
    text->setStyleSheet(QStringLiteral("QTextBrowser { background: %1; color: %2; border: none; }")
                            .arg(kBg.name(), kText.name()));
    auto *doc = text->document();
    fillMessage(doc, message);
    doc->setTextWidth(wide);
    text->setFixedSize(wide, qMin(qCeil(doc->size().height()), high));
    text->verticalScrollBar()->setValue(0);
}

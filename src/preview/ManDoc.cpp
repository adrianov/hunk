// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "ManDoc.hpp"

#include "ManText.hpp"

#include <QStringList>

void flushPara(ManDoc *doc)
{
    if (doc->para.isEmpty())
        return;
    const QString tag = doc->pre ? QStringLiteral("pre") : QStringLiteral("p");
    doc->html += QStringLiteral("<%1 data-sourcepos=\"%2-%3\">%4</%1>")
                     .arg(tag)
                     .arg(doc->from)
                     .arg(doc->line)
                     .arg(doc->para);
    doc->para.clear();
}

void addText(ManDoc *doc, const QString &text)
{
    if (doc->from <= 0)
        doc->from = doc->line;
    if (!doc->para.isEmpty())
        doc->para += doc->pre ? QLatin1Char('\n') : QLatin1Char(' ');
    doc->para += manText(text, &doc->font);
}

void endTp(ManDoc *doc)
{
    if (!doc->tp)
        return;
    flushPara(doc);
    doc->html += QStringLiteral("</dd>");
    doc->tp = false;
    doc->term.clear();
}

void endDl(ManDoc *doc)
{
    endTp(doc);
    if (!doc->dl)
        return;
    doc->html += QStringLiteral("</dl>");
    doc->dl = false;
}

void startHead(ManDoc *doc, const QString &tag, const QString &text)
{
    endDl(doc);
    flushPara(doc);
    doc->html += QStringLiteral("<%1 data-sourcepos=\"%2-%2\">%3</%1>")
                     .arg(tag)
                     .arg(doc->line)
                     .arg(manText(text, &doc->font));
    doc->from = 0;
}

void openDl(ManDoc *doc)
{
    if (!doc->dl) {
        doc->html += QStringLiteral("<dl>");
        doc->dl = true;
    } else
        endTp(doc);
    flushPara(doc);
    doc->tp = true;
    doc->from = doc->line;
}

void breakPara(ManDoc *doc)
{
    endDl(doc);
    flushPara(doc);
    doc->from = 0;
}

void startIp(ManDoc *doc, const QString &rest)
{
    if (rest.isEmpty()) {
        breakPara(doc);
        return;
    }
    openDl(doc);
    doc->term = manText(rest, &doc->font);
    doc->html += QStringLiteral("<dt data-sourcepos=\"%1-%1\">%2</dt><dd>").arg(doc->line).arg(doc->term);
}

void takeTpLine(ManDoc *doc, const QString &text)
{
    if (!doc->term.isEmpty()) {
        addText(doc, text);
        return;
    }
    doc->term = manText(text, &doc->font);
    doc->html += QStringLiteral("<dt data-sourcepos=\"%1-%1\">%2</dt><dd>").arg(doc->line).arg(doc->term);
}

void fontLine(ManDoc *doc, const QString &macro, const QString &rest)
{
    if (doc->from <= 0)
        doc->from = doc->line;
    const QStringList args = rest.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (int i = 0; i < args.size(); ++i) {
        if (!doc->para.isEmpty())
            doc->para += QLatin1Char(' ');
        doc->para += manFont(args.at(i), manAlt(macro, i), &doc->font);
    }
}

void fillMode(ManDoc *doc, const QString &macro)
{
    flushPara(doc);
    doc->pre = macro == QLatin1String("nf");
}

void takeBlank(ManDoc *doc)
{
    if (doc->pre)
        addText(doc, QString());
    else if (doc->tp)
        flushPara(doc);
    else
        breakPara(doc);
}

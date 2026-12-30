// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "ManHtml.hpp"

#include "ManDoc.hpp"
#include "ManText.hpp"

#include <QStringList>

namespace {

bool takeHead(ManDoc *doc, const QString &macro, const QString &rest)
{
    if (macro != QLatin1String("SH") && macro != QLatin1String("SS"))
        return false;
    startHead(doc, macro == QLatin1String("SH") ? QStringLiteral("h2") : QStringLiteral("h3"), rest);
    return true;
}

bool takeBreak(ManDoc *doc, const QString &macro, const QString &rest)
{
    if (macro == QLatin1String("TP")) {
        openDl(doc);
        return true;
    }
    if (macro == QLatin1String("IP")) {
        startIp(doc, rest);
        return true;
    }
    if (macro != QLatin1String("PP") && macro != QLatin1String("P") && macro != QLatin1String("LP"))
        return false;
    breakPara(doc);
    return true;
}

bool takeFill(ManDoc *doc, const QString &macro)
{
    if (macro != QLatin1String("nf") && macro != QLatin1String("fi"))
        return false;
    fillMode(doc, macro);
    return true;
}

bool takeKnown(ManDoc *doc, const QString &macro, const QString &rest)
{
    return takeHead(doc, macro, rest) || takeBreak(doc, macro, rest) || takeFill(doc, macro);
}

bool skipMacro(const QString &macro)
{
    return macro.startsWith(QLatin1Char('"')) || macro == QLatin1String("TH");
}

void takeRest(ManDoc *doc, const QString &macro, const QString &rest)
{
    if (manFontMacro(macro))
        fontLine(doc, macro, rest);
    else if (!rest.isEmpty())
        addText(doc, rest);
}

void takeMacro(ManDoc *doc, const QString &line)
{
    const QString body = line.mid(1).trimmed();
    const int space = body.indexOf(QLatin1Char(' '));
    const QString macro = space < 0 ? body : body.left(space);
    const QString rest = space < 0 ? QString() : body.mid(space + 1).trimmed();
    if (!skipMacro(macro) && !takeKnown(doc, macro, rest))
        takeRest(doc, macro, rest);
}

void takeLine(ManDoc *doc, const QString &line)
{
    ++doc->line;
    if (line.trimmed().isEmpty())
        takeBlank(doc);
    else if (line.startsWith(QLatin1Char('.')) || line.startsWith(QLatin1Char('\'')))
        takeMacro(doc, line);
    else if (doc->tp)
        takeTpLine(doc, line);
    else
        addText(doc, line);
}

} // namespace

QString manHtml(const QString &source)
{
    ManDoc doc;
    for (const QString &line : source.split(QLatin1Char('\n')))
        takeLine(&doc, line);
    endDl(&doc);
    flushPara(&doc);
    return doc.html;
}

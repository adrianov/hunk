// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>

struct ManDoc {
    QString html;
    QString para;
    QString font;
    QString term;
    bool pre = false;
    bool tp = false;
    bool dl = false;
    int from = 0;
    int line = 0;
};

void flushPara(ManDoc *doc);
void addText(ManDoc *doc, const QString &text);
void endDl(ManDoc *doc);
void startHead(ManDoc *doc, const QString &tag, const QString &text);
void openDl(ManDoc *doc);
void startIp(ManDoc *doc, const QString &rest);
void takeTpLine(ManDoc *doc, const QString &text);
void fontLine(ManDoc *doc, const QString &macro, const QString &rest);
void breakPara(ManDoc *doc);
void fillMode(ManDoc *doc, const QString &macro);
void takeBlank(ManDoc *doc);

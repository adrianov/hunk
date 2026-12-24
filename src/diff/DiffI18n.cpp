// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "I18nKey.hpp"

// The locale entry a Command-click on a translation key opens, or a not-found entry.
I18nDef DiffCanvas::i18nJump(const TextMark &hit) const
{
    if (!hit.code || hit.file < 0 || hit.file >= m_doc.files.size() || m_root.isEmpty())
        return {};
    const QString key = hoverI18nKey(hit.file, hit.row, hit.old, hit.pos);
    if (key.isEmpty())
        return {};
    return i18nDef(m_root, key);
}

// Command-clicking a translation key opens the locale file at the line that defines
// it, the way a method name opens its def. A key with no entry stays quiet.
bool DiffCanvas::openI18n(const TextMark &hit)
{
    const I18nDef def = i18nJump(hit);
    if (!def.found())
        return false;
    emit openDefinition(def.path, def.line, false);
    return true;
}

// Hovering a translation key shows the text the repository's locale files give it,
// the way the blame gutter shows a line's author. A key with no entry stays quiet.
void DiffCanvas::hoverI18n(int x, int y)
{
    QString tip;
    const TextMark hit = textAt(x, y);
    if (hit.code && hit.file >= 0 && hit.file < m_doc.files.size() && !m_root.isEmpty()) {
        const QString key = hoverI18nKey(hit.file, hit.row, hit.old, hit.pos);
        if (!key.isEmpty())
            tip = i18nDef(m_root, key).text;
    }
    if (toolTip() != tip)
        setToolTip(tip);
}

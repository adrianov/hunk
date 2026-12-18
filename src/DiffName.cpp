// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "LangTune.hpp"
#include "RubyDetail.hpp"

namespace {

QString dotReceiver(const QString &text, const QList<SynSpan> &spans, int column)
{
    for (const SynSpan &span : spans) {
        if (column < span.start || column >= span.end || span.start < 1 || text.at(span.start - 1) != QLatin1Char('.'))
            continue;
        return rubyReceiver(text, span.start);
    }
    return {};
}

QString spanName(const QString &text, const QList<SynSpan> &spans, int column, const QString &path)
{
    const LangTune *tune = langTune(langFor(path));
    if (!tune)
        return {};
    for (const SynSpan &span : spans) {
        if (column < span.start || column >= span.end || !tuneKind(tune, span.kind))
            continue;
        return tune->name ? tune->name(text, span.start, span.end, span.kind) : text.mid(span.start, span.end - span.start);
    }
    return {};
}

QString ledReceiver(const QString &root, const QString &path, int line, int column, const QString &name,
                    const QString &text, const QString &receiver)
{
    const QString lead = rubyTyped(defSpot(root, path, line, column, name, receiver), text);
    return lead.isEmpty() ? receiver : lead;
}

QString assocSig(const QString &root, const QString &path, int line, const QString &text)
{
    if (!text.trimmed().endsWith(QLatin1Char(',')))
        return text;
    const QStringList lines = linesFor(root, path);
    if (line < 1 || line > lines.size() || lines.at(line - 1) != text)
        return text;
    return rubyJoin(lines, line, rubySigEnd(lines, line));
}

QString hoverName(const QString &root, const QString &path, int line, int column, QString name, const QString &text)
{
    if (name.isEmpty())
        name = rubyClassQuote(text, column);
    const QString assoc = rubyAssocClass(text, column, name, assocSig(root, path, line, text));
    return assoc.isEmpty() ? name : assoc;
}

} // namespace

QString DiffCanvas::methodName(int file, int row, bool old, int column, int *line, QString *receiver,
                               bool *onDef) const
{
    const FileDiff &fileDiff = m_doc.files.at(file);
    const DiffRow &lineRow = fileDiff.rows.at(row);
    const QString path = sidePath(fileDiff, old);
    const QString text = old ? lineRow.leftText : lineRow.rightText;
    const QList<SynSpan> spans = old ? lineRow.leftSyn : lineRow.rightSyn;
    *line = old ? lineRow.leftNum : lineRow.rightNum;
    QString name = spanName(text, spans, column, path);
    if (name.isEmpty())
        name = rubyGroupName(m_root, path, *line, column);
    name = hoverName(m_root, path, *line, column, name, text);
    if (receiver)
        *receiver = ledReceiver(m_root, path, *line, column, name, text, dotReceiver(text, spans, column));
    if (onDef)
        *onDef = rubyLineDeclares(text, name);
    return name;
}

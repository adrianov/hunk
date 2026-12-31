// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "CppNav.hpp"
#include "I18nKey.hpp"
#include "LangTune.hpp"
#include "RubyDetail.hpp"

#include <QFileInfo>

namespace {

bool rubyFile(const QString &path)
{
    const Lang lang = langFor(path);
    return lang == Lang::Ruby || lang == Lang::Erb || lang == Lang::Slim;
}

QString dotReceiver(const QString &text, const QList<SynSpan> &spans, int column)
{
    for (const SynSpan &span : spans) {
        if (column < span.start || column >= span.end || span.start < 1 || text.at(span.start - 1) != QLatin1Char('.'))
            continue;
        return rubyReceiver(text, span.start);
    }
    return {};
}

bool markBefore(const QString &text, int start, QChar right, QChar left)
{
    return start > 1 && text.at(start - 1) == right && text.at(start - 2) == left;
}

int receiverAt(const QString &text, int start)
{
    if (start > 0 && text.at(start - 1) == QLatin1Char('.'))
        return start;
    if (markBefore(text, start, QLatin1Char('>'), QLatin1Char('-')) || markBefore(text, start, QLatin1Char(':'), QLatin1Char(':')))
        return start - 1;
    return -1;
}

// The name before ".", "->", or "::" so a C++ call can pick that type's method.
QString cppReceiver(const QString &text, const QList<SynSpan> &spans, int column)
{
    for (const SynSpan &span : spans) {
        if (column < span.start || column >= span.end)
            continue;
        const int at = receiverAt(text, span.start);
        if (at >= 0)
            return rubyReceiver(text, at);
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
                    const QString &text, const QString &receiver, bool old)
{
    const QString lead = rubyTyped(defSpot(root, path, line, column, name, receiver, false, old), text);
    return lead.isEmpty() ? receiver : lead;
}

QString assocSig(const QString &root, const QString &path, int line, const QString &text, bool old)
{
    if (!text.trimmed().endsWith(QLatin1Char(',')))
        return text;
    const QStringList lines = linesFor(root, path, old);
    if (line < 1 || line > lines.size() || lines.at(line - 1) != text)
        return text;
    return rubyJoin(lines, line, rubySigEnd(lines, line));
}

QString hoverName(const QString &root, const QString &path, int line, int column, QString name, const QString &text,
                  bool old)
{
    if (name.isEmpty())
        name = rubyClassQuote(text, column);
    if (name.isEmpty())
        name = rubyActionQuote(root, path, line, column, text, old);
    const QString assoc = rubyAssocClass(text, column, name, assocSig(root, path, line, text, old));
    return assoc.isEmpty() ? name : assoc;
}

// Hovering an include line names the header it opens: the quoted path is a String
// span, which no tune hovers, so the line would otherwise be cold.
QString cppIncName(const QString &text)
{
    const QString inc = cppIncPath(text);
    return inc.isEmpty() ? QString() : QFileInfo(inc).completeBaseName();
}

QString fileName(bool ruby, const QString &root, const QString &path, int line, int column, const QString &text,
                 const QList<SynSpan> &spans, bool old)
{
    QString name = spanName(text, spans, column, path);
    if (name.isEmpty() && langFor(path) == Lang::Cpp)
        name = cppIncName(text);
    if (!ruby)
        return name;
    if (name.isEmpty())
        name = rubyGroupName(root, path, line, column, old);
    return hoverName(root, path, line, column, name, text, old);
}

QString fileReceiver(bool ruby, const QString &root, const QString &path, int line, int column, const QString &name,
                     const QString &text, const QList<SynSpan> &spans, bool old)
{
    if (!ruby)
        return cppReceiver(text, spans, column);
    QString receiver = dotReceiver(text, spans, column);
    if (receiver.isEmpty())
        receiver = rubyNewRecv(root, path, line, column, text, old);
    return ledReceiver(root, path, line, column, name, text, receiver, old);
}

bool rubyOnDef(const QString &root, const QString &path, int line, const QString &text, const QString &name, bool old)
{
    if (rubyLineDeclares(text, name))
        return true;
    const QStringList lines = linesFor(root, path, old);
    if (line < 1 || line > lines.size() || lines.at(line - 1) != text)
        return false;
    return rubyAttrOn(lines, line, name) || rubyHashOn(lines, line, name);
}

} // namespace

// The translation key under the pointer, when it is the argument of an I18n.t call.
QString DiffCanvas::hoverI18nKey(int file, int row, bool old, int pos) const
{
    const FileDiff &fileDiff = m_doc.files.at(file);
    const DiffRow &lineRow = fileDiff.rows.at(row);
    const QString text = old ? lineRow.leftText : lineRow.rightText;
    return i18nKeyAt(text, pos);
}

QString DiffCanvas::methodName(int file, int row, bool old, int column, int *line, QString *receiver,
                               bool *onDef) const
{
    const FileDiff &fileDiff = m_doc.files.at(file);
    const DiffRow &lineRow = fileDiff.rows.at(row);
    const QString path = sidePath(fileDiff, old);
    const QString text = old ? lineRow.leftText : lineRow.rightText;
    const QList<SynSpan> spans = old ? lineRow.leftSyn : lineRow.rightSyn;
    *line = old ? lineRow.leftNum : lineRow.rightNum;
    const bool ruby = rubyFile(path);
    const QString name = fileName(ruby, m_root, path, *line, column, text, spans, old);
    if (receiver)
        *receiver = fileReceiver(ruby, m_root, path, *line, column, name, text, spans, old);
    if (onDef)
        *onDef = ruby && rubyOnDef(m_root, path, *line, text, name, old);
    return name;
}

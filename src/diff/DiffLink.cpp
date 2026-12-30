// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "DiffCanvas.hpp"

#include "DiffCassette.hpp"
#include "DiffPartial.hpp"
#include "DiffWiki.hpp"
#include "SyntaxRule.hpp"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QUrl>

namespace {

// The target of the [label](target) under the column, without its title.
QString linkTarget(const QString &text, const QList<SynSpan> &spans, int column)
{
    for (const SynSpan &span : spans) {
        if (text.mid(span.start - 2, 2) == QLatin1String("](") && text.lastIndexOf(QLatin1Char('['), span.start) <= column
            && column <= span.end)
            return text.mid(span.start, span.end - span.start).section(QLatin1Char(' '), 0, 0);
    }
    return {};
}

// That target as a path from the root, which a leading '/' names, as on GitHub.
// Empty for a URL, an #anchor, or a path outside the root.
QString linkRel(const QString &doc, const QUrl &target)
{
    if (!target.scheme().isEmpty() || target.path().isEmpty())
        return {};
    const QString rel = QUrl::fromLocalFile(QLatin1Char('/') + doc).resolved(target).path(QUrl::FullyDecoded).mid(1);
    return rel.startsWith(QLatin1String("../")) ? QString() : rel;
}

// Targets for the path-like word under the column, such as config/initializers/http.rb in a comment:
// beside the doc first, then from the root unless it starts with "./" or "../".
QStringList pathTargets(const QString &text, int column)
{
    static const QRegularExpression path(QStringLiteral(R"(((?:\.\.?/)*)\.?[\w-]+(?:[./]+[\w-]+)+)"));
    for (auto it = path.globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch match = it.next();
        if (column < match.capturedStart() || column >= match.capturedEnd())
            continue;
        const QString word = match.captured();
        return match.capturedLength(1) ? QStringList{word} : QStringList{word, QLatin1Char('/') + word};
    }
    return {};
}

QStringList rubyNames(const QString &word)
{
    return word.endsWith(QLatin1String(".rb")) ? QStringList{word}
                                               : QStringList{word + QLatin1String(".rb"), word};
}

QStringList loadTargets(const QString &word)
{
    if (word.startsWith(QLatin1Char('.')))
        return rubyNames(word);
    static const char *dirs[] = {"", "spec/", "test/", "lib/", "app/", nullptr};
    QStringList targets;
    for (const char *const *dir = dirs; *dir; ++dir) {
        for (const QString &name : rubyNames(word))
            targets.append(QLatin1Char('/') + QLatin1String(*dir) + name);
    }
    return targets;
}

// require_relative beside the doc; require from the root and common load paths. .rb when omitted.
QStringList requireTargets(const QString &text, int column, bool relative)
{
    static const QRegularExpression rel(QStringLiteral(R"((?<!\w)require_relative\s*\(?\s*(['"])([^'"]+)\1)"));
    static const QRegularExpression abs(QStringLiteral(R"((?<!\w)require(?!_relative)\s*\(?\s*(['"])([^'"]+)\1)"));
    for (auto it = (relative ? rel : abs).globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch match = it.next();
        if (column < match.capturedStart(2) || column >= match.capturedEnd(2))
            continue;
        return relative ? rubyNames(match.captured(2)) : loadTargets(match.captured(2));
    }
    return {};
}

// The first of those targets, read from the doc, that is a file under the root.
QString firstFile(const QString &root, const QString &doc, const QStringList &targets)
{
    for (const QString &target : targets)
        if (const QString rel = linkRel(doc, QUrl(target)); !rel.isEmpty() && QFileInfo(QDir(root).filePath(rel)).isFile())
            return rel;
    return {};
}

// require_relative stays beside the file; require uses the root and load paths. Other hits use a
// markdown link or a plain path, then a Rails partial from a view, then a VCR cassette.
QStringList linkTargets(Lang lang, const QString &doc, const QString &text, const QList<SynSpan> &spans, int column)
{
    if (lang == Lang::Ruby) {
        if (const QStringList relative = requireTargets(text, column, true); !relative.isEmpty())
            return relative;
        if (const QStringList required = requireTargets(text, column, false); !required.isEmpty())
            return required;
    }
    const QString target = lang == Lang::Markdown ? linkTarget(text, spans, column) : QString();
    const QStringList paths = pathTargets(text, column);
    const QString word = paths.value(0);
    return QStringList{target} + paths + railsPartials(doc, text, column, word)
        + vcrCassettes(doc, text, column, word);
}

// Whether the markdown target opens in the browser instead of the diff.
bool linkScheme(const QString &target)
{
    const QUrl url(target);
    return url.scheme() == QLatin1String("http") || url.scheme() == QLatin1String("https")
        || url.scheme() == QLatin1String("mailto");
}

// One row's target: the markdown link, require, require_relative, Rails partial,
// VCR cassette, or path under the pointer, then a wiki link in markdown. An
// external markdown link returns its URL, which opens in the browser.
QString rowLink(const QString &root, const QString &doc, const QString &text, const QList<SynSpan> &syn, int column)
{
    const QStringList targets = linkTargets(langFor(doc), doc, text, syn, column);
    if (const QString rel = firstFile(root, doc, targets); !rel.isEmpty())
        return rel;
    if (langFor(doc) != Lang::Markdown)
        return {};
    if (linkScheme(targets.value(0)))
        return targets.value(0);
    return wikiResolve(root, doc, wikiTarget(text, column));
}

} // namespace

// The repository file named by the markdown link, require, require_relative, a Rails partial, a VCR cassette, or the path under the pointer.
QString DiffCanvas::linkPath(const TextMark &hit) const
{
    if (!hit.code || m_root.isEmpty())
        return {};
    const FileDiff &file = m_doc.files.at(hit.file);
    const DiffRow &row = file.rows.at(hit.row);
    return rowLink(m_root, sidePath(file, hit.old), hit.old ? row.leftText : row.rightText,
                   hit.old ? row.leftSyn : row.rightSyn, hit.pos);
}

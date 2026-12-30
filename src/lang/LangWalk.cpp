// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

#include <QDir>
#include <QFile>

namespace {

QString readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll());
}

QStringList textLines(const QString &text)
{
    QStringList lines = text.split(QLatin1Char('\n'));
    for (QString &line : lines) {
        if (line.endsWith(QLatin1Char('\r')))
            line.chop(1);
    }
    return lines;
}

bool wordChar(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_');
}

bool wordEdge(const QString &text, int at, int end)
{
    const bool left = at == 0 || !wordChar(text.at(at - 1));
    const bool right = end >= text.size() || !wordChar(text.at(end));
    return left && right;
}

bool hasWord(const QString &text, const QString &name)
{
    if (name.isEmpty())
        return false;
    int from = 0;
    while (from < text.size()) {
        const int at = text.indexOf(name, from);
        if (at < 0)
            return false;
        const int end = at + name.size();
        if (wordEdge(text, at, end))
            return true;
        from = end;
    }
    return false;
}

bool wordIn(const QString &text, const QString &name)
{
    if (hasWord(text, name))
        return true;
    // A boolean field :name is stored as name?; the file may only contain name.
    const QString stem = langPredStem(name);
    if (!stem.isEmpty() && hasWord(text, stem))
        return true;
    const int cut = name.lastIndexOf(QStringLiteral("::"));
    return cut >= 0 && hasWord(text, name.mid(cut + 2));
}

QStringList namesIn(const QString &text, const QStringList &names)
{
    QStringList hit;
    for (const QString &name : names) {
        if (wordIn(text, name))
            hit.append(name);
    }
    return hit;
}

void appendNamed(const QStringList &names, const QHash<QString, QList<LangDef>> &local,
                 QHash<QString, QList<LangDef>> *out)
{
    for (const QString &name : names) {
        const QList<LangDef> found = local.value(name);
        if (!found.isEmpty())
            (*out)[name].append(found);
    }
}

// A generated method name may be missing from the define_method line.
bool defineFile(const QString &text)
{
    return text.contains(QLatin1String("define_method"));
}

void noteText(const QString &text, const QString &path, const QStringList &names, const LangTune *tune,
              QHash<QString, QList<LangDef>> *out, QHash<QString, QList<LangDef>> *uses)
{
    const QStringList hit = namesIn(text, names);
    const bool generated = hit.isEmpty() && defineFile(text);
    if (hit.isEmpty() && !generated)
        return;
    const QStringList lines = textLines(text);
    QHash<QString, QList<LangDef>> local;
    tune->note(lines, path, &local);
    appendNamed(generated ? names : hit, local, out);
    if (!uses || !tune->use || generated)
        return;
    local.clear();
    tune->use(lines, path, hit, &local);
    appendNamed(hit, local, uses);
}

} // namespace

void langNotePaths(const QString &root, const QStringList &paths, const QStringList &names,
                   QHash<QString, QList<LangDef>> *out, QHash<QString, QList<LangDef>> *uses)
{
    for (const QString &path : paths) {
        const LangTune *tune = langTune(langFor(path));
        if (tune && tune->note)
            noteText(readFile(QDir(root).filePath(path)), path, names, tune, out, uses);
    }
}

// Notes one file from the worktree, or from the previous revision when `old` is set.
void langNoteFile(const QString &root, const QString &path, bool old, const QStringList &names,
                  QHash<QString, QList<LangDef>> *out, QHash<QString, QList<LangDef>> *uses)
{
    const LangTune *tune = langTune(langFor(path));
    if (!tune || !tune->note || root.isEmpty() || path.isEmpty())
        return;
    const QString rev = old ? langRev() : QString();
    const QString text = rev.isEmpty() ? readFile(QDir(root).filePath(path)) : revText(root, rev, path);
    noteText(text, path, names, tune, out, uses);
}

void langWalk(const QString &root, const QStringList &names, QHash<QString, QList<LangDef>> *out,
             QHash<QString, QList<LangDef>> *uses)
{
    QStringList named = langNameHits(root, names);
    QStringList paths;
    if (workHits(root, names, &paths)) {
        for (const QString &path : paths) {
            if (!named.contains(path))
                named.append(path);
        }
        langNotePaths(root, named, names, out, uses);
        return;
    }
    langNotePaths(root, langTreeFiles(root), names, out, uses);
}

void langWalkRev(const QString &root, const QString &rev, const QStringList &names, QHash<QString, QList<LangDef>> *out,
                 QHash<QString, QList<LangDef>> *uses)
{
    if (root.isEmpty() || rev.isEmpty() || names.isEmpty())
        return;
    const QHash<QString, QString> texts = revTexts(root, rev, names);
    for (auto it = texts.cbegin(); it != texts.cend(); ++it) {
        const LangTune *tune = langTune(langFor(it.key()));
        if (tune && tune->note)
            noteText(it.value(), it.key(), names, tune, out, uses);
    }
}

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

// A form or URL `action:` name opens that controller def or admin action.

#include "LangTune.hpp"
#include "RubyDetail.hpp"

namespace {

constexpr int kActionKey = 6;

bool keyEdge(const QString &text, int at, int n)
{
    const int end = at + n;
    const bool left = at == 0 || !rubyWordChar(text.at(at - 1));
    return left && (end >= text.size() || !rubyWordChar(text.at(end)));
}

bool identName(const QString &name)
{
    QString word;
    int next = 0;
    return rubyWord(name, 0, &word, &next) && next == name.size();
}

bool colonAt(const QString &text, int key, int n)
{
    const int at = rubySkip(text, key + n);
    return at < text.size() && text.at(at) == QLatin1Char(':')
        && (at + 1 >= text.size() || text.at(at + 1) != QLatin1Char(':'));
}

int valueAt(const QString &text, int key)
{
    return colonAt(text, key, kActionKey) ? rubySkip(text, rubySkip(text, key + kActionKey) + 1) : -1;
}

bool quotedAt(const QString &text, int at)
{
    return at < text.size() && (text.at(at) == QLatin1Char('\'') || text.at(at) == QLatin1Char('"'));
}

bool takeName(const QString &text, int at, int column, bool quoted, QString *name)
{
    RubyArg arg;
    if (at < 0 || rubyTake(text, at, &arg) != RubyKind::Found || !identName(arg.name))
        return false;
    if (column < arg.start || column >= arg.end || (quoted && !quotedAt(text, at)))
        return false;
    *name = arg.name;
    return true;
}

QString actionAt(const QString &text, int column, bool quoted)
{
    QString name;
    for (int from = 0; from < text.size();) {
        const int key = text.indexOf(QLatin1String("action"), from);
        if (key < 0)
            return {};
        from = key + kActionKey;
        if (keyEdge(text, key, kActionKey) && takeName(text, valueAt(text, key), column, quoted, &name))
            return name;
    }
    return {};
}

bool hasHelper(const QString &text)
{
    static const char *words[] = {"form_for", "form_with", "form_tag", "simple_form_for", "semantic_form_for",
                                  "active_admin_form_for", "button_to", "link_to", "redirect_to", "url_for",
                                  nullptr};
    for (const char *const *item = words; *item; ++item) {
        const QString word = QLatin1String(*item);
        for (int at = text.indexOf(word); at >= 0; at = text.indexOf(word, at + 1)) {
            if (rubyWordHit(text, at, word))
                return true;
        }
    }
    return false;
}

bool urlKey(const QString &text)
{
    for (int from = 0; from < text.size();) {
        const int key = text.indexOf(QLatin1String("url"), from);
        if (key < 0)
            return false;
        from = key + 3;
        if (keyEdge(text, key, 3) && colonAt(text, key, 3))
            return true;
    }
    return false;
}

bool urlLine(const QString &text)
{
    return hasHelper(text) || urlKey(text);
}

bool urlNear(const QStringList &lines, int line)
{
    for (int at = line; at >= 1 && line - at < kRubyArgLook; --at) {
        if (urlLine(lines.at(at - 1)))
            return true;
    }
    return false;
}

bool onAction(const QStringList &lines, const LangSpot &spot)
{
    return spot.line >= 1 && spot.line <= lines.size() && urlNear(lines, spot.line)
        && actionAt(lines.at(spot.line - 1), spot.column, false) == spot.name;
}

} // namespace

// Quoted `action: 'create'` under the column, when that line is a form or URL helper.
QString rubyActionQuote(const QString &root, const QString &path, int line, int column, const QString &text,
                        bool old)
{
    const QString name = actionAt(text, column, true);
    if (name.isEmpty())
        return {};
    if (urlLine(text))
        return name;
    const QStringList lines = rubyFileLines(root, path, line, old);
    return !lines.isEmpty() && urlNear(lines, line) ? name : QString();
}

bool rubyActionExtra(const LangSpot &spot, LangDef *out)
{
    if (spot.name.isEmpty() || !spot.receiver.isEmpty())
        return false;
    const QStringList lines = rubyFileLines(spot.root, spot.path, spot.line, spot.old);
    if (lines.isEmpty() || !onAction(lines, spot))
        return false;
    *out = rubyActionPick(langHitsFor(spot, Lang::Ruby), spot.path);
    return true;
}

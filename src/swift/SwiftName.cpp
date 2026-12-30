// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SwiftNav.hpp"

namespace {

bool reserved(const QString &word)
{
    static const char *const words[] = {"class", "struct", "enum",    "extension", "protocol",
                                        "actor", "func",   "typealias", "init",    "deinit",
                                        "var",   "let",    "self",   "nil",       "return",
                                        "if",    "for",    "while",  "guard",     "switch",
                                        "case",  "import", nullptr};
    for (const char *const *item = words; *item; ++item) {
        if (word == QLatin1String(*item))
            return true;
    }
    return false;
}

bool listed(const char *const *words, const QString &word)
{
    for (const char *const *item = words; *item; ++item) {
        if (word == QLatin1String(*item))
            return true;
    }
    return false;
}

QString identAt(const QString &code, int at)
{
    int end = at;
    while (end < code.size() && swiftWord(code.at(end)))
        ++end;
    return code.mid(at, end - at);
}

char swiftKind(const QString &word)
{
    if (word == QLatin1String("func") || word == QLatin1String("init") || word == QLatin1String("deinit"))
        return 'f';
    return word == QLatin1String("var") || word == QLatin1String("let") ? 'p' : 't';
}

QString swiftNameAfter(const QString &code, int at, const QString &word)
{
    int next = at + word.size();
    while (next < code.size() && !swiftWord(code.at(next)))
        ++next;
    return identAt(code, next);
}

// init or deinit names itself; `.init(...)` is a call and declares nothing.
QString swiftInitName(const QString &code, int at, const QString &word, char *kind)
{
    if (at > 0 && code.at(at - 1) == QLatin1Char('.'))
        return QString();
    if (kind)
        *kind = 'f';
    return word;
}

// Name declared by the keyword at `at`; empty for a modifier such as `class func`.
QString swiftNameAt(const QString &code, int at, const QString &word, char *kind)
{
    if (word == QLatin1String("init") || word == QLatin1String("deinit"))
        return swiftInitName(code, at, word, kind);
    const QString name = swiftNameAfter(code, at, word);
    if (name.isEmpty() || reserved(name))
        return QString();
    if (kind)
        *kind = swiftKind(word);
    return name;
}

} // namespace

QString swiftDeclName(const QString &code, char *kind)
{
    static const char *const heads[] = {"class",    "struct", "enum",   "extension", "protocol", "actor",
                                        "typealias", "func",  "init",   "deinit",    "var",      "let",
                                        nullptr};
    for (int at = 0; at < code.size(); ++at) {
        if (!swiftWord(code.at(at)))
            continue;
        const QString word = identAt(code, at);
        if (listed(heads, word)) {
            const QString name = swiftNameAt(code, at, word, kind);
            if (!name.isEmpty())
                return name;
        }
        at += qMax(word.size() - 1, 0);
    }
    return {};
}

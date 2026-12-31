// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

const LangTune *rubyLayer();
const LangTune *tmplLayer();
const LangTune *envLayer();
const LangTune *cppLayer();
const LangTune *rustLayer();
const LangTune *swiftLayer();
const LangTune *jsLayer();
const LangTune *pyLayer();
const LangTune *goLayer();
const LangTune *htmlLayer();

namespace {

const LangTune *const *layers()
{
    static const LangTune *list[] = {rubyLayer(),  envLayer(), cppLayer(), rustLayer(), swiftLayer(), jsLayer(),
                                     pyLayer(),    goLayer(),  nullptr};
    return list;
}

} // namespace

const char *const *langSkipDirs()
{
    static const char *names[] = {"vendor", "tmp",         "node_modules", ".git",     "log",    "coverage",
                                  "storage", "public",      "build",        "dist",     "target", "__pycache__",
                                  "venv",    ".venv",       ".tox",         nullptr};
    return names;
}

bool langSkipDir(const QString &name)
{
    for (const char *const *item = langSkipDirs(); *item; ++item) {
        if (name == QLatin1String(*item))
            return true;
    }
    return false;
}

void langAddSkip(QStringList *args)
{
    for (const char *const *item = langSkipDirs(); *item; ++item)
        args->append(QStringLiteral(":(exclude,glob)**/") + QLatin1String(*item) + QStringLiteral("/**"));
}

QString langPredStem(const QString &name)
{
    return name.size() > 1 && name.endsWith(QLatin1Char('?')) ? name.chopped(1) : QString();
}

bool sameNavLang(Lang lang, const QString &path)
{
    const Lang defLang = langFor(path);
    return defLang == lang || (lang == Lang::Js && defLang == Lang::Html);
}

const LangTune *langTune(Lang lang)
{
    if (lang == Lang::Erb || lang == Lang::Slim)
        return tmplLayer();
    if (lang == Lang::Html)
        return htmlLayer();
    for (const LangTune *const *item = layers(); *item; ++item) {
        if ((*item)->lang == lang)
            return *item;
    }
    return nullptr;
}

bool tuneKind(const LangTune *tune, SynKind kind)
{
    if (kind == SynKind::Method)
        return tune->method;
    if (kind == SynKind::Variable)
        return tune->variable;
    if (kind == SynKind::Type)
        return tune->type;
    return kind == SynKind::Keyword && tune->keyword;
}

QString langSeek(const QString &root, const QString &path, int line, const QString &name, bool old)
{
    const LangTune *tune = langTune(langFor(path));
    if (tune && tune->seek)
        return tune->seek(root, path, line, name, old);
    return name;
}

void langReset(int ticket)
{
    for (const LangTune *const *item = layers(); *item; ++item) {
        if ((*item)->reset)
            (*item)->reset(ticket);
    }
}

// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "LangTune.hpp"

void langPush(QHash<QString, QList<LangDef>> *out, const QString &path, const QString &name, int line,
              const QString &comment, const QString &signature, const QString &owner)
{
    if (!out || name.isEmpty())
        return;
    LangDef def;
    def.path = path;
    def.line = line;
    def.comment = comment;
    def.signature = signature;
    def.owner = owner;
    (*out)[name].append(def);
}

void langBraces(QList<LangFrame> *stack, const QString &code, int from)
{
    for (int at = from; at < code.size(); ++at) {
        if (code.at(at) == QLatin1Char('{'))
            stack->append({'s', QString(), QString()});
        else if (code.at(at) == QLatin1Char('}') && !stack->isEmpty())
            stack->removeLast();
    }
}

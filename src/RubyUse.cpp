// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

bool nameHit(const QString &line, int at, const QString &name)
{
    if (!rubyWordHit(line, at, name))
        return false;
    const int end = at + name.size();
    return end >= line.size() || (line.at(end) != QLatin1Char('?') && line.at(end) != QLatin1Char('!'));
}

bool nameAt(const QString &line, const QString &name)
{
    int from = 0;
    while (from < line.size()) {
        const int at = line.indexOf(name, from);
        if (at < 0)
            return false;
        if (nameHit(line, at, name))
            return true;
        from = at + qMax(1, name.size());
    }
    return false;
}

bool definedHere(const QString &line, const QString &name)
{
    QString found;
    if (rubyDefName(line, &found) && found == name)
        return true;
    if (rubyTypeName(line, &found) && found == name)
        return true;
    return rubyAssign(line, &found) && found == name;
}

// :SIZES is a symbol; Foo::SIZES is a constant path. Trailing SIZES: is a hash key.
bool marked(const QString &line, int at, int end)
{
    if (at > 0 && line.at(at - 1) == QLatin1Char(':') && (at < 2 || line.at(at - 2) != QLatin1Char(':')))
        return true;
    return end < line.size() && line.at(end) == QLatin1Char(':');
}

bool callHere(const QString &line, const QString &name)
{
    int from = 0;
    while (from < line.size()) {
        const int at = line.indexOf(name, from);
        if (at < 0)
            return false;
        if (nameHit(line, at, name) && !marked(line, at, at + name.size()))
            return true;
        from = at + qMax(1, name.size());
    }
    return false;
}

bool hideConst(const QString &line)
{
    const int at = rubySkip(line, 0);
    return line.mid(at).startsWith(QLatin1String("private_constant"))
        || line.mid(at).startsWith(QLatin1String("public_constant"));
}

QString receiverAt(const QString &line, int at)
{
    if (at < 1 || line.at(at - 1) != QLatin1Char('.'))
        return {};
    int start = at - 1;
    while (start > 0 && rubyWordChar(line.at(start - 1)))
        --start;
    return line.mid(start, at - 1 - start);
}

bool ownReceiver(const QString &receiver, const QString &owner)
{
    if (receiver.isEmpty() || !receiver.at(0).isUpper())
        return true;
    return rubyOwns(owner, receiver);
}

bool keptUse(const QString &line, const QString &name)
{
    if (name.isEmpty() || definedHere(line, name) || !nameAt(line, name))
        return false;
    if (name.at(0).isUpper())
        return !hideConst(line) && callHere(line, name);
    return callHere(line, name) || rubyCallbackUse(line, name);
}

QString scopeText(const QStringList &lines)
{
    QStringList bits;
    for (const QString &line : lines) {
        if (line.contains(QStringLiteral("::")))
            bits.append(line);
    }
    return bits.join(QLatin1Char('\n'));
}

} // namespace

bool rubyForeignCall(const QString &line, const QString &name, const QString &owner)
{
    int from = 0;
    bool foreign = false;
    while (from < line.size()) {
        const int at = line.indexOf(name, from);
        if (at < 0)
            return foreign;
        if (!nameHit(line, at, name)) {
            from = at + 1;
            continue;
        }
        if (ownReceiver(receiverAt(line, at), owner))
            return false;
        foreign = true;
        from = at + name.size();
    }
    return foreign;
}

void rubyUses(const QStringList &lines, const QString &path, const QStringList &names, QHash<QString, QList<LangDef>> *out)
{
    const QString scopes = scopeText(lines);
    for (int line = 1; line <= lines.size(); ++line) {
        const QString text = lines.at(line - 1);
        if (text.trimmed().startsWith(QLatin1Char('#')))
            continue;
        for (const QString &name : names) {
            if (!keptUse(text, name))
                continue;
            LangDef use;
            use.path = path;
            use.line = line;
            use.signature = rubyJoin(lines, line, rubyUseEnd(lines, line));
            // Owner field holds :: lines for cite ranking only; the popup shows signature alone.
            use.owner = scopes;
            (*out)[name].append(use);
        }
    }
}

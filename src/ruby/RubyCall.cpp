// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RubyDetail.hpp"

namespace {

bool hasWord(const QString &text, const QString &name)
{
    int from = 0;
    while (from < text.size()) {
        const int at = text.indexOf(name, from);
        if (at < 0)
            return false;
        if (rubyWordHit(text, at, name))
            return true;
        from = at + 1;
    }
    return false;
}

bool namesOwner(const QString &text, const QString &owner)
{
    if (hasWord(text, owner))
        return true;
    const int cut = owner.lastIndexOf(QLatin1String("::"));
    return cut >= 0 && hasWord(text, owner.mid(cut + 2));
}

int namedDot(const QString &text, const QString &name)
{
    int from = 0;
    while (from < text.size()) {
        const int at = text.indexOf(name, from);
        if (at < 0)
            return -1;
        if (rubyNameHit(text, at, name) && at > 0 && text.at(at - 1) == QLatin1Char('.'))
            return at;
        from = at + 1;
    }
    return -1;
}

QString useLine(const QString &root, const LangDef &use)
{
    const QStringList lines = linesFor(defSpot(root, use.path, use.line, 0, {}, {}, false, use.old));
    if (use.line < 1 || use.line > lines.size())
        return {};
    return lines.at(use.line - 1);
}

QString callClass(const QString &root, const LangDef &use, const QString &text, int at)
{
    const QString built = rubyNewRecv(root, use.path, use.line, at, text, use.old);
    if (built.endsWith(QLatin1String(".new")))
        return built.left(built.size() - 4);
    const QString recv = rubyReceiver(text, at);
    return !recv.isEmpty() && recv.at(0).isUpper() ? recv : QString();
}

// 1 when this dotted call names the class, -1 when it names another class or no class, 0 when unknown.
int callFit(const QString &root, const LangDef &use, const QString &name, const QString &owner)
{
    const QString text = useLine(root, use);
    const int at = namedDot(text, name);
    if (at < 0)
        return 0;
    const QString klass = callClass(root, use, text, at);
    if (!klass.isEmpty())
        return rubyOwns(owner, klass) ? 1 : -1;
    return rubyReceiver(text, at).isEmpty() ? -1 : 0;
}

} // namespace

// A call in another file belongs to this class when the receiver names it.
bool rubyCiteFit(const QString &root, const LangDef &use, const QString &name, const QString &owner)
{
    const int fit = callFit(root, use, name, owner);
    if (fit != 0)
        return fit > 0;
    // Signature may use a short class (CatalogSource.model). Scopes need the full owner so
    // Aws::Client in another file does not count as TimeSlots::Client for result.failure.
    return namesOwner(use.signature, owner) || hasWord(use.owner, owner);
}

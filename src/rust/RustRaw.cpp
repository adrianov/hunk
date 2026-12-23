// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "RustNav.hpp"

namespace {

bool rawHead(const QString &line, int i, int *at)
{
    if (i > 0 && rustWord(line.at(i - 1)))
        return false;
    *at = i;
    if (line.at(*at) == QLatin1Char('b') || line.at(*at) == QLatin1Char('c'))
        ++*at;
    return *at < line.size() && line.at(*at) == QLatin1Char('r');
}

bool lifeStart(QChar ch)
{
    return ch.isLetter() || ch == QLatin1Char('_');
}

} // namespace

bool rustRawAt(const QString &line, int i, int *hashes, int *quote)
{
    int at = 0;
    if (!rawHead(line, i, &at))
        return false;
    ++at;
    *hashes = 0;
    while (at < line.size() && line.at(at) == QLatin1Char('#')) {
        ++*hashes;
        ++at;
    }
    if (at >= line.size() || line.at(at) != QLatin1Char('"'))
        return false;
    *quote = at;
    return true;
}

bool rustRawEnd(const QString &line, int i, int hashes)
{
    if (i + hashes >= line.size() || line.at(i) != QLatin1Char('"'))
        return false;
    for (int n = 1; n <= hashes; ++n) {
        if (line.at(i + n) != QLatin1Char('#'))
            return false;
    }
    return true;
}

bool rustLifetime(const QString &line, int i)
{
    if (i + 1 >= line.size() || !lifeStart(line.at(i + 1)))
        return false;
    int at = i + 2;
    while (at < line.size() && rustWord(line.at(at)))
        ++at;
    return at >= line.size() || line.at(at) != QLatin1Char('\'');
}

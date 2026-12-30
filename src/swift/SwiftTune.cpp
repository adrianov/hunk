// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "SwiftNav.hpp"

#include "LangTune.hpp"

const LangTune *swiftLayer()
{
    static const LangTune tune = {
        .lang = Lang::Swift,
        .method = true,
        .variable = true,
        .type = true,
        .note = swiftWalk,
        .use = swiftUses,
    };
    return &tune;
}

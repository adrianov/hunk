// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "PyNav.hpp"

#include "LangTune.hpp"

const LangTune *pyLayer()
{
    static const LangTune tune = {
        .lang = Lang::Py,
        .method = true,
        .variable = true,
        .type = true,
        .note = pyWalk,
        .use = pyUses,
    };
    return &tune;
}

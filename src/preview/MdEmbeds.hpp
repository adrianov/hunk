// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "MdHtml.hpp"

#include <QString>

// Obsidian picture embeds (`![[Picture.png]]`) become plain markdown images
// pointing at the resolved file, so the rendered note draws them inline. Text
// lines keep their count, so change marks stay aligned. `root` is the vault
// the wiki links resolve in, `doc` the note, `dir` the folder it lives in.
void inlineEmbeds(MdSide *side, const QString &root, const QString &doc, const QString &dir);

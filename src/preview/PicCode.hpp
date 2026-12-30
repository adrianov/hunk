// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include <QByteArray>
#include <QImage>

QImage readWebp(const QByteArray &bytes);
QImage readAvif(const QByteArray &bytes);
QImage readSvg(const QByteArray &bytes);

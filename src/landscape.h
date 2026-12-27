// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "calculator.h"
#include "config.h"

namespace landscape {
constexpr int width = 428, height = 142;
constexpr int left = 17, top = 34, sx = 3, sy = 6;
constexpr int bottom = top + 16*sy;
constexpr uint16_t paper = 0xe759, ink = 0x3207;
static_assert(left + 131*sx <= width && bottom <= height, "bitmap must fit");

struct Settings {
    bool flip = board::flip, bgr = board::bgr, invert = board::invert;
    int offset = board::panelOffset;
    uint8_t madctl() const { return (flip ? 0x60 : 0xa0) | (bgr ? 8 : 0); }
    int firstRow() const { return flip ? offset : 168 - height - offset; }
};
static_assert(board::panelOffset >= 0 && board::panelOffset <= 168-height, "invalid offset");

// RGB565 in host order. The transfer layer sends the high byte first.
void scanline(uint16_t *out, int y, const calc::Display &d, bool pattern);
bool changed(int y, const calc::Display &before, const calc::Display &after);
}

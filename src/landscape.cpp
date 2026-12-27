// SPDX-License-Identifier: GPL-3.0-only
#include "landscape.h"
#include <cstring>
#include <algorithm>
#include "free42/core_display.h"

namespace landscape {
// Free42 uses a 5-column character set, one byte per column.
static void label(uint16_t *out, int x, int row, const char *s) {
    for (; *s; ++s, x += 12) {
        const unsigned char *glyph = get_char(*s);
        for (int i = 0; i < 5; ++i)
            if (glyph[i] & (1 << row)) out[x+2*i] = out[x+2*i+1] = ink;
    }
}

static void header(uint16_t *out, int y, const calc::Display &d) {
    if (y < 9 || y >= 25) return;
    int row = (y-9)/2;
    int a = d.indicators;
    if (a & 1) {
        std::fill(out+left+row, out+left+15-row, ink);
        std::fill(out+left+26-row, out+left+27+row, ink);
    }
    if (a & 2) label(out, 68, row, "SHIFT");
    if (a & 4) label(out, 146, row, "PRT");
    if (a & 8) label(out, 200, row, "RUN");
    if (a & 16) label(out, 254, row, "GRAD");
    else if (a & 32) label(out, 254, row, "RAD");
    if (d.status & calc::Beep) label(out, 186, row, "!");
    if (d.status & calc::LowBattery) label(out, 304, row, "BAT");
    if (d.status & calc::StorageError) label(out, 340, row, "ERR FS");
    else if (d.status & calc::Pending) label(out, 400, row, "*");
}

void scanline(uint16_t *out, int y, const calc::Display &d, bool pattern) {
    if (pattern) {
        // Visible white frame, thin black inset, RGB bands and an upper-left marker.
        constexpr uint16_t bands[] = {0xf800,0x07e0,0x001f};
        for (int x = 0; x < width; ++x) {
            int edge = std::min(std::min(x,width-1-x),std::min(y,height-1-y));
            out[x] = edge < 2 ? 0xffff : edge < 5 ? 0 : bands[x*3/width];
            if (x >= 12 && x < 28 && y >= 12 && y < 28) out[x] = 0xffff;
        }
        return;
    }
    std::fill(out, out+width, paper);
    if (y < top) return header(out, y, d);
    if (y >= bottom) return;
    // Same bitmap for numbers, programs, graphics and all six menu buttons.
    const uint8_t *bits = d.pixels[(y-top)/sy];
    for (int x = 0; x < 131; ++x)
        if (bits[x/8] & (1 << (x%8)))
            std::fill_n(out + left + sx*x, sx, ink);
}

bool changed(int y, const calc::Display &before, const calc::Display &after) {
    if (y < top)
        return y >= 9 && y < 25 && (before.indicators != after.indicators ||
                                    before.status != after.status);
    if (y >= bottom) return false;
    int r = (y-top)/sy;
    return memcmp(before.pixels[r], after.pixels[r], 17) != 0;
}
} // namespace landscape

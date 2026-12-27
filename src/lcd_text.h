// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>

// Shadow of the Free42 text operations, in its original character set.
// No pointers or bools here: we store this record with the snapshot.
struct LcdText {
    uint8_t lines[2][22];
    uint8_t keys[6][7];
    uint8_t menu, graphic;
    void clear(int row);
};
extern LcdText lcdText;

struct Frame {
    uint8_t cells[4][20];
    uint8_t glyphs[8][8];
    void render();
    void printSerial() const;
};

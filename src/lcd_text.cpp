// SPDX-License-Identifier: GPL-3.0-only
#include "lcd_text.h"
#include "calculator.h"
#include <cstring>
#include "free42/core_display.h"

LcdText lcdText{};
void LcdText::clear(int row) {
    memset(lines[row], ' ', 22);
    if (row == 1) {
        menu = 0;
        memset(keys, ' ', sizeof(keys));
    }
}

static int used(const uint8_t *s, int n) {
    while (n && s[n-1] == ' ') --n;
    return n;
}

// Fit 22 columns without losing an exponent or a final digit.
static int writeLine(uint8_t cells[][20], int row, const uint8_t *s) {
    int len = used(s, 22);
    memcpy(cells[row++], s, len > 20 ? 20 : len);
    if (len > 20) memcpy(cells[row++], s+20, len-20);
    return row;
}

void Frame::render() {
    memset(cells, ' ', sizeof(cells));
    memset(glyphs, 0, sizeof(glyphs));
    using namespace calc;
    if (screen.status & Off) return;

    int a = screen.indicators;
    int first = used(lcdText.lines[0], 22) > 20 ? 2 : 1;
    int second = lcdText.menu ? 2 : used(lcdText.lines[1], 22) > 20 ? 2 : 1;
    int row = first + second < 4 ? 1 : 0;
    if (row) {
        memcpy(cells[0], a & 16 ? "GRAD" : a & 32 ? "RAD " : "DEG ", 4);
        if (a & 2) memcpy(cells[0]+5, "SHIFT", 5);
        if (a & 1) memcpy(cells[0]+11, "^\016", 2);
        if (a & 8) memcpy(cells[0]+14, "RUN", 3);
        if (a & 4) cells[0][17] = 'P';
        if (screen.status & Beep) cells[0][18] = '!';
        if (screen.status & StorageError) memcpy(cells[0]+14, "ERR FS", 6);
        else if (screen.status & Pending) cells[0][19] = '*';
    }
    row = writeLine(cells, row, lcdText.lines[0]);
    if (lcdText.menu) {
        // Six labels in button order. Each slot has six cells and a gap.
        for (int k = 0; k < 6; ++k) {
            uint8_t *dst = cells[2+k/3] + 7*(k%3);
            const uint8_t *label = lcdText.keys[k];
            int n = used(label, 7);
            dst[0] = '1'+k;
            if (n <= 4) {
                dst[1] = ':';
                memcpy(dst+2, label, n);
            } else {
                memcpy(dst+1, label, 5);
                if (n > 5) dst[5] = label[n-1] == '*' ? '*' : 26;
            }
        }
    } else {
        row = writeLine(cells, row, lcdText.lines[1]);
        if (lcdText.graphic && row < 4) memcpy(cells[row], "Grafico via serial", 18);
    }

    // HD44780 has eight programmable glyphs. Use the Free42 bitmaps for
    // mathematical symbols missing from the ASCII part of the LCD ROM.
    uint8_t symbols[8];
    int count = 0;
    for (auto &line : cells) for (auto &c : line) {
        if (c == 128) c = ':';
        if (c == 129) c = 'Y';
        if (c == 133) c = 'X';
        if (c == 6) c = '>';
        if (c == 24) c = 'E';
        if (c == 31) c = '*';
        if (c >= 32 && c <= 125 && c != '^' && c != 92) continue;
        int i = 0;
        while (i < count && symbols[i] != c) ++i;
        if (i == 8 || c > 137) { c = '?'; continue; }
        if (i == count) {
            symbols[count++] = c;
            const unsigned char *bitmap = get_char(c);
            for (int y = 0; y < 8; ++y)
                for (int x = 0; x < 5; ++x)
                    if (bitmap[x] & (1 << y)) glyphs[i][y] |= 16 >> x;
        }
        c = i;
    }
}

void Frame::printSerial() const {
    for (const auto &line : cells) {
        char s[21];
        for (int i = 0; i < 20; ++i) s[i] = line[i] < 8 ? '?' : line[i];
        s[20] = '\n';
        device::print(s, sizeof(s));
    }
}

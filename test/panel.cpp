#include <initializer_list>
// SPDX-License-Identifier: GPL-3.0-only
// Capture the actual SPI stream. Emulate the controller's write window to
// validate byte order, dimensions, menu placement and incremental updates.
#include <Arduino.h>
#include <driver/spi_master.h>
#include "nv3007.h"
#include "keypad.h"

using namespace landscape;
static int pins[40], op, y0, y1, origin, written;
static bool on;
static uint16_t gram[168][width];
static const uint16_t border = 0xffff;

void digitalWrite(int pin, int state) { pins[pin] = state; }
int spi_bus_initialize(int,spi_bus_config_t *b,int) {
    assert(b->miso_io_num == -1 && b->max_transfer_sz >= 4*2*width);
    return 0;
}
int spi_bus_add_device(int,spi_device_interface_config_t *cfg,spi_device_handle_t *p) {
    assert(cfg->spics_io_num == board::cs && cfg->mode == 0);
    *p = 1;
    return 0;
}
int spi_device_polling_transmit(spi_device_handle_t panel, spi_transaction_t *tx) {
    assert(panel == 1 && tx->length%8 == 0);
    auto buf = tx->flags & SPI_TRANS_USE_TXDATA ? tx->tx_data : static_cast<const uint8_t*>(tx->tx_buffer);
    size_t len = tx->length/8;
    if (!pins[board::dc]) {
        assert(len == 1);
        op = buf[0];
        if (op == 0x28) on = false;
        if (op == 0x29) on = true;
    } else if (op == 0x36) {
        assert(len == 1 && (buf[0] & 0x20));
        origin = (buf[0]&0x80) ? 14 : 12;
    } else if (op == 0x2a) {
        assert(len == 4 && buf[0]==0 && buf[1]==0 && (buf[2]*256+buf[3])==width-1);
    } else if (op == 0x2b) {
        assert(len == 4);
        y0 = buf[0]*256+buf[1]; y1 = buf[2]*256+buf[3];
        assert(y0 >= 0 && y1 >= y0 && y1 < 168);
    } else if (op == 0x2c) {
        assert(len == size_t(y1-y0+1)*width*2);
        for (int y = y0; y <= y1; ++y) for (int x = 0; x < width; ++x) {
            gram[y][x] = buf[0]*256 + buf[1];
            buf += 2;
        }
        written += y1-y0+1;
    }
    return 0;
}

static void capture(const char *name) {
    FILE *out = fopen(name, "wb");
    assert(out);
    fprintf(out,"P6\n%d %d\n255\n",width,height);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            unsigned c = gram[y+origin][x];
            fputc((c>>11)*255/31,out);
            fputc(((c>>5)&63)*255/63,out);
            fputc((c&31)*255/31,out);
        }
    }
    assert(fclose(out) == 0);
}

static void verify(Nv3007 &lcd) {
    lcd.refresh(calc::screen);
    int total = written;
    lcd.refresh(calc::screen);
    assert(written == total);
    for (int y = 0; y < 16*sy; ++y) for (int x = 0; x < 131*sx; ++x) {
        auto byte = calc::screen.pixels[y/sy][(x/sx)/8];
        uint16_t expected = byte & (1 << ((x/sx)%8)) ? ink : paper;
        assert(gram[origin+top+y][left+x] == expected);
    }
}

void testPanel() {
    bool used[40]{};
    auto claim = [&](int n){assert(n>=0 && n<40 && !used[n]); used[n]=true;};
    for (int p : board::rows) claim(p);
    for (int p : board::cols) claim(p);
    for (int p : {board::sck,board::mosi,board::cs,board::reset,board::dc,board::backlight}) claim(p);

    claim(board::lowBatteryPin);
    Nv3007 lcd;
    lcd.begin();
    assert(pins[board::backlight]==0);
    calc::start("build/screen-test",false);
    const int number[] = {19,29,35,31,20,29,34,13,34,37};
    for (int key : number) calc::tap(key);
    assert(calc::save());
    verify(lcd);
    assert(on && pins[board::backlight] && written == height);
    capture("build/pilha.ppm");
    written = 0;
    calc::tap(28); calc::tap(24);
    assert(calc::save());
    verify(lcd);
    assert(written > 0 && written < height);
    capture("build/base.ppm");
    const auto original = calc::screen.status;
    calc::screen.status |= calc::LowBattery;
    written = 0;
    verify(lcd);
    assert(written == 16);
    int inkPixels = 0;
    for (int y = 9; y < 25; ++y) for (int x = 304; x < 340; ++x)
        inkPixels += gram[origin+y][x] == ink;
    assert(inkPixels > 0);
    capture("build/bateria.ppm");
    calc::screen.status = original;
    verify(lcd);
    // White-on-dark menu labels. Each separator is exactly one source pixel wide.
    for (int i=0; i<6; ++i) {
        int count=0;
        for (int y=9; y<16; ++y) {
            auto row = gram[origin+top+y*sy];
            for (int x=0; x<21; ++x) count += row[left+(i*22+x)*sx] == ink;
            if (i<5) assert(row[left+(i*22+21)*sx] == paper);
        }
        assert(count > 40 && count < 147);
    }
    calc::tap(2); verify(lcd);
    calc::tap(3); verify(lcd);
    lcd.adjust('t'); lcd.refresh(calc::screen);
    assert(gram[origin][0] == border && gram[origin+141][427]==border);
    assert(gram[origin+71][40]==0xf800 && gram[origin+71][214]==0x07e0 && gram[origin+71][390]==0x001f);
    lcd.adjust('t'); lcd.adjust('r'); verify(lcd);
    assert(origin == 12);
    lcd.power(false); assert(!on && !pins[board::backlight]);
    lcd.power(true); verify(lcd); assert(on && pins[board::backlight]);
    puts("OK: NV3007, 37 teclas sem conflito de GPIO, SPI simulado, RGB565, 6 legendas, repouso");
}

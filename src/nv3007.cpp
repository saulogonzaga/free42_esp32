// SPDX-License-Identifier: GPL-3.0-only
#include "nv3007.h"
#include "nv3007_table.h"
#include <Arduino.h>
#include <driver/spi_master.h>

namespace {
using namespace landscape;
spi_device_handle_t panel;
constexpr int rowsPerTransfer = 4;
DMA_ATTR uint16_t stripe[rowsPerTransfer][width];

void transmit(bool data, const void *buf, size_t count) {
    spi_transaction_t transaction{};
    transaction.length = count * 8;
    if (count <= sizeof(transaction.tx_data)) {
        transaction.flags = SPI_TRANS_USE_TXDATA;
        memcpy(transaction.tx_data, buf, count);
    } else {
        transaction.tx_buffer = buf;
    }
    digitalWrite(board::dc, data ? HIGH : LOW);
    ESP_ERROR_CHECK(spi_device_polling_transmit(panel, &transaction));
}

void command(uint8_t op, const uint8_t *data = nullptr, size_t len = 0) {
    transmit(false, &op, 1);
    if (len) transmit(true, data, len);
}

void range(uint8_t op, int start, int end) {
    uint8_t bytes[] = {uint8_t(start>>8), uint8_t(start), uint8_t(end>>8), uint8_t(end)};
    command(op, bytes, 4);
}
}

void Nv3007::begin() {
    pinMode(board::backlight, OUTPUT);
    digitalWrite(board::backlight, LOW);
    pinMode(board::reset, OUTPUT);
    pinMode(board::dc, OUTPUT);
    spi_bus_config_t bus{};
    bus.sclk_io_num = board::sck;
    bus.mosi_io_num = board::mosi;
    bus.miso_io_num = bus.quadwp_io_num = bus.quadhd_io_num = -1;
    bus.data4_io_num = bus.data5_io_num = bus.data6_io_num = bus.data7_io_num = -1;
    bus.max_transfer_sz = sizeof(stripe);
    ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO));
    spi_device_interface_config_t dev{};
    dev.mode = 0;
    dev.clock_speed_hz = board::spiHz;
    dev.spics_io_num = board::cs;
    dev.queue_size = 1;
    dev.flags = SPI_DEVICE_HALFDUPLEX | SPI_DEVICE_NO_DUMMY;
    ESP_ERROR_CHECK(spi_bus_add_device(SPI3_HOST, &dev, &panel));
    initPanel();
}

void Nv3007::initPanel() {
    digitalWrite(board::reset, LOW);
    delay(100);
    digitalWrite(board::reset, HIGH);
    delay(150);
    command(0x11); // wake analog circuits before vendor registers
    delay(150);
    for (size_t p = 0; p < sizeof(panelCommands);) {
        uint8_t op = panelCommands[p++], count = panelCommands[p++];
        command(op, panelCommands+p, count);
        p += count;
    }
    const uint8_t rgb565 = 0x05;
    command(0x3a, &rgb565, 1);
    command(0x11);
    delay(220);
    configure();
    // DISPON follows the first complete image, avoiding uninitialized pixels.
}

void Nv3007::configure() {
    uint8_t mode = settings.madctl();
    command(0x36, &mode, 1);
    command(settings.invert ? 0x21 : 0x20);
    full = true;
}

void Nv3007::power(bool on) {
    if (on) {
        initPanel();
    } else {
        digitalWrite(board::backlight, LOW);
        command(0x28);
        delay(20);
        command(0x10);
        delay(120);
    }
}

bool Nv3007::adjust(int c) {
    switch (c) {
        case 't': pattern = !pattern; break;
        case 'r': settings.flip = !settings.flip; break;
        case 'b': settings.bgr = !settings.bgr; break;
        case 'i': settings.invert = !settings.invert; break;
        case 'o': settings.offset = settings.offset == 12 ? 14 : 12; break;
        default: return false;
    }
    configure();
    Serial.printf("NV3007 teste=%d flip=%d bgr=%d invert=%d panelOffset=%d\n",
                  pattern, settings.flip, settings.bgr, settings.invert, settings.offset);
    return true;
}

void Nv3007::refresh(const calc::Display &screen) {
    if (!full && (pattern || !memcmp(&screen, &last, sizeof(last)))) return;
    int y = 0;
    while (y < height) {
        if (!full && !changed(y, last, screen)) { ++y; continue; }
        int first = y;
        do {
            auto &line = stripe[y-first];
            scanline(line, y, screen, pattern);
            for (auto &pixel : line) pixel = __builtin_bswap16(pixel);
            ++y;
        } while (y < height && y-first < rowsPerTransfer && (full || changed(y, last, screen)));
        range(0x2a, 0, width-1);
        range(0x2b, settings.firstRow()+first, settings.firstRow()+y-1);
        command(0x2c);
        transmit(true, stripe, (y-first)*sizeof(stripe[0]));
    }
    if (full) {
        command(0x29);
        digitalWrite(board::backlight, HIGH);
    }
    full = false;
    last = screen;
}

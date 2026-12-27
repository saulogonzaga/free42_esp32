// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
namespace board {
// Pinagem do ESP32 classico sem PSRAM. Usar numeros GPIO, nao do conector.
constexpr uint8_t rows[] = {13, 14, 16, 17, 18, 19, 23};
constexpr uint8_t cols[] = {25, 34, 35, 36, 39, 4};
constexpr uint8_t keys[7][6] = {
    { 1,  2,  3,  4,  5,  6},
    { 7,  8,  9, 10, 11, 12},
    {13, 14, 15, 16, 17,  0},
    {18, 19, 20, 21, 22,  0},
    {23, 24, 25, 26, 27,  0},
    {28, 29, 30, 31, 32,  0},
    {33, 34, 35, 36, 37,  0}
};
// NV3007 2.79" TFT. C2..C5 exigem pull-ups externos de 10k para 3V3.
constexpr int sck = 22, mosi = 21, reset = 26, dc = 27, cs = 32;
constexpr int backlight = 33; // Apenas sinal logico ativo alto, nunca alimentar LEDs.
// LBO ativo baixo via SN74LVC1G17 a 3,3 V. Nunca ligue LBO diretamente.
constexpr int lowBatteryPin = 5;
constexpr int spiHz = 20000000;
constexpr bool flip = false, bgr = false, invert = false;
constexpr int panelOffset = 12; // margem nativa na RAM de 168 colunas
constexpr uint32_t debounceMs = 18, sleepMs = 10 * 60 * 1000;
}

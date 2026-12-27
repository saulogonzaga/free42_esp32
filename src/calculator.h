// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>

namespace calc {
constexpr int shift = 28, exitKey = 33;
constexpr uint32_t saveDelay = 30000;
enum Status : uint8_t { Pending = 1, StorageError = 2, Off = 4, Busy = 8, Beep = 16, LowBattery = 32 };

// Original bitmap for display and serial diagnostics. Least significant bit first.
struct Display {
    uint8_t pixels[16][17];
    uint8_t indicators; // up/down, shift, print, run, G, RAD
    uint8_t status;
};
static_assert(sizeof(Display) == 274, "Unexpected padding");
extern Display screen;

void start(const char *path, bool restore);
void press(int key);
void release();
void tap(int key);
void tick();
void sampleBattery(bool low);
bool save();
bool idle();
bool alwaysOn();
void sleep();
}

// Hardware services supplied by the ESP32 or the native test driver.
namespace device {
uint32_t now();
void delayMs(int ms);
uint32_t available();
uint32_t random32();
void print(const char *data, int len);
void beep(int tone);
}

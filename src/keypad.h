// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "config.h"

class Keypad {
    int candidate = 0, stable = 0;
    uint32_t since = 0;
    bool blocked = false;
public:
    // A second contact is ambiguous without diodes. Release the current
    // key and wait for all contacts to open before accepting another.
    int update(int sample, uint32_t now) {
        if (sample != candidate) {
            candidate = sample;
            since = now;
        }
        if (now - since >= board::debounceMs) {
            if (candidate < 0) blocked = true;
            if (candidate == 0) blocked = false;
            stable = blocked ? 0 : candidate;
        }
        return stable;
    }
};

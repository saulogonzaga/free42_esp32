// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "landscape.h"

class Nv3007 {
    calc::Display last{};
    landscape::Settings settings;
    bool full = true, pattern = false;
    void initPanel();
    void configure();
public:
    void begin();
    void power(bool on);
    void refresh(const calc::Display &screen);
    bool adjust(int c);
};

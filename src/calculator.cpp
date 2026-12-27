// SPDX-License-Identifier: GPL-3.0-only
#include "calculator.h"
#include <cstring>
#include <sys/time.h>
#include <time.h>
#include "free42/core_main.h"
#include "free42/shell.h"
#include "free42/shell_spool.h"

namespace calc {
Display screen{};
static const char *snapshot;
static bool running, enqueued, timeout, requestedOff;
static uint32_t sliceStart, lastAction, timeoutAt, holdAt;
static int held, repeat;
// LBO is a live signal, independent of the Free42 snapshot.
static bool batterySample, saveOnWarning;
static uint32_t batterySince;

enum Hold { None, Repeat, Show, Null };
static Hold hold;

static bool due(uint32_t when) { return int32_t(device::now() - when) >= 0; }

static void changed() {
    screen.status |= Pending;
    lastAction = device::now();
}

static void powerOn() {
    quitting = false;
    screen.status &= ~Off;
    running = core_powercycle();
    core_repaint_display();
    if (running) changed();
}

void start(const char *path, bool restore) {
    screen = {};
    batterySample = saveOnWarning = false;
    snapshot = path;
    held = 0;
    timeout = requestedOff = false;
    core_settings = {false, false, true, false, true};
    if (!core_init(restore ? path : nullptr)) snapshot = nullptr;
    if (!snapshot) screen.status |= StorageError;
    powerOn();
    lastAction = device::now();
}

bool idle() { return !held && !running && !program_running() && !timeout; }
bool alwaysOn() { return shell_always_on(-1); }

void sampleBattery(bool low) {
    const uint32_t now = device::now();
    if (low != batterySample) {
        batterySample = low;
        batterySince = now;
    }
    // Reject brief supply dips and require a stable recovery to rearm.
    if (low == bool(screen.status & LowBattery) ||
        now - batterySince < (low ? 500u : 3000u)) return;
    if (low) {
        screen.status |= LowBattery;
        saveOnWarning = (screen.status & Pending) != 0;
    } else {
        screen.status &= ~LowBattery;
    }
}

bool save() {
    if (!idle()) return false;
    saveOnWarning = false; // only one early attempt per falling edge
    if (!snapshot) return false;
    if (!(screen.status & Pending)) return true;
    lastAction = device::now();
    if (!core_save_state(snapshot)) {
        screen.status |= StorageError;
        return false;
    }
    screen.status &= ~(Pending | StorageError);
    return true;
}

void sleep() {
    if (!idle()) return;
    // Do not signal a successful power-off if the snapshot failed.
    if ((screen.status & Pending) && !save()) {
        quitting = false;
        return;
    }
    screen.status |= Off;
}

void press(int key) {
    if (held || key < 1 || key > 37) return;
    if (screen.status & Off) {
        if (key == exitKey) powerOn();
        return;
    }
    changed();
    if (timeout && key != shift) {
        timeout = false;
        core_timeout3(false);
    }
    held = key;
    sliceStart = device::now();
    running = core_keydown(key, &enqueued, &repeat);
    hold = enqueued || running ? None : repeat ? Repeat : Show;
    holdAt = device::now() + (repeat == 1 ? 1000 : repeat ? 500 : 250);
}

void release() {
    if (!held) return;
    held = 0;
    sliceStart = device::now();
    if (!enqueued) running = core_keyup();
    lastAction = device::now();
}

void tap(int key) {
    if (held) return;
    press(key);
    release();
    tick();
}

void tick() {
    if (screen.status & Off) return;
    sliceStart = device::now();
    if (timeout && due(timeoutAt)) {
        timeout = false;
        if (core_timeout3(true)) running = true;
    }
    if (held && hold != None && due(holdAt)) {
        if (hold == Repeat) {
            repeat = core_repeat();
            if (!repeat) hold = Show;
            holdAt = device::now() + (repeat == 1 ? 200 : repeat ? 100 : 250);
        } else if (hold == Show) {
            core_keytimeout1();
            hold = Null;
            holdAt = device::now() + 1750;
        } else {
            core_keytimeout2();
            hold = None;
        }
    }
    if (running) {
        bool queued;
        int rate;
        running = core_keydown(0, &queued, &rate);
        changed();
    }
    if (running || program_running() || timeout) screen.status |= Busy;
    else screen.status &= ~Busy;
    if (requestedOff && !held) {
        requestedOff = timeout = running = false;
        sleep();
    } else if (saveOnWarning || ((screen.status & Pending) && due(lastAction + saveDelay))) {
        save();
    }
}
} // namespace calc

const char *shell_platform() { return "3.5.7 ESP32"; }
void shell_blitter(const char *bits, int stride, int, int, int, int) {
    for (int y = 0; y < 16; ++y)
        memcpy(calc::screen.pixels[y], bits + stride*y, 17);
}
void shell_annunciators(int updn, int shift, int print, int run, int g, int rad) {
    int values[] = {updn, shift, print, run, g, rad};
    for (int i = 0; i < 6; ++i) {
        if (values[i] > 0) calc::screen.indicators |= 1 << i;
        if (values[i] == 0) calc::screen.indicators &= ~(1 << i);
    }
}
void shell_request_timeout3(int delay) {
    calc::timeout = true;
    calc::timeoutAt = device::now() + delay;
}
bool shell_wants_cpu() { return device::now() - calc::sliceStart >= 5; }
void shell_powerdown() { calc::requestedOff = true; }
void shell_beeper(int tone) {
    calc::screen.status |= calc::Beep;
    device::beep(tone);
}
void shell_delay(int duration) { device::delayMs(duration); }
uint8 shell_get_mem() { return device::available(); }
bool shell_low_battery() { return calc::screen.status & calc::LowBattery; }
int8 shell_random_seed() {
    return (int64_t(device::random32() & 0x7fffffff) << 32) | device::random32();
}
uint4 shell_milliseconds() { return device::now(); }
const char *shell_number_format() { return ",.33"; }
int shell_date_format() { return 1; }
bool shell_clk24() { return true; }
void shell_get_time_date(uint4 *time, uint4 *date, int *weekday) {
    timeval tv{};
    gettimeofday(&tv, nullptr);
    tm local{};
    localtime_r(&tv.tv_sec, &local);
    if (date) *date = (1900 + local.tm_year)*10000 + (1 + local.tm_mon)*100 + local.tm_mday;
    if (time) *time = local.tm_hour*1000000 + local.tm_min*10000 + local.tm_sec*100 + tv.tv_usec/10000;
    if (weekday) *weekday = local.tm_wday;
}
void shell_print(const char *text, int length, const char *, int, int, int, int, int) {
    if (!text) return;
    char buf[5*64];
    for (int i = 0; i < length; i += 64)
        device::print(buf, hp2ascii(buf, text+i, length-i < 64 ? length-i : 64));
    device::print("\n", 1);
}
void shell_message(const char *message) { device::print(message, strlen(message)); }
void shell_log(const char *message) { shell_message(message); }

// SPDX-License-Identifier: GPL-3.0-only
#include <Arduino.h>
#include <LittleFS.h>
#include <driver/gpio.h>
#include <esp_partition.h>
#include <esp_sleep.h>
#include <sys/stat.h>
#include "calculator.h"
#include "nv3007.h"
#include "lcd_text.h"
#include "keypad.h"

SET_LOOP_TASK_STACK_SIZE(32768);
static Nv3007 lcd;
static Keypad keypad;
static uint32_t activity, beepAt;
static int current;
static const char stateFile[] = "/littlefs/calc.bin";

namespace device {
uint32_t now() { return millis(); }
void delayMs(int ms) { delay(ms); }
uint32_t available() { return ESP.getFreeHeap(); }
uint32_t random32() { return esp_random(); }
void print(const char *s, int len) { Serial.write((const uint8_t*)s, len); }
void beep(int) { beepAt = millis(); }
}

// A failed mount could mean damaged data. Only format erased flash.
static bool mountStorage() {
    if (LittleFS.begin(false)) return true;
    auto p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
    if (!p) return false;
    uint8_t buf[1024];
    for (size_t i = 0; i < p->size; i += sizeof(buf)) {
        if (esp_partition_read(p, i, buf, sizeof(buf)) != ESP_OK) return false;
        for (uint8_t b : buf) if (b != 0xff) return false;
    }
    return LittleFS.begin(true);
}

static int scan() {
    int found = 0;
    for (int r = 0; r < 7; ++r) {
        digitalWrite(board::rows[r], LOW);
        delayMicroseconds(12);
        for (int c = 0; c < 6; ++c)
            if (!digitalRead(board::cols[c]))
                found = found || !board::keys[r][c] ? -1 : board::keys[r][c];
        digitalWrite(board::rows[r], HIGH); // release open-drain output
    }
    return found;
}

static void suspend() {
    // EXIT is at L7/C1. Hold L7 low during light sleep, with C1 pulled up.
    const gpio_num_t wake = gpio_num_t(board::cols[0]);
    lcd.power(false);
    digitalWrite(board::rows[6], LOW);
    gpio_wakeup_enable(wake, GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    Serial.flush();
    esp_light_sleep_start();
    gpio_wakeup_disable(wake);
    digitalWrite(board::rows[6], HIGH);
    // Consume the wake key so it won't close a menu.
    while (scan() != 0) delay(5);
    delay(board::debounceMs);
    calc::tap(calc::exitKey);
    lcd.power(true);
    activity = millis();
}

static void serialInput() {
    static int number = 0;
    int c = Serial.read();
    if (c >= '0' && c <= '9') {
        number = min(99, number*10+c-'0');
        return;
    }
    if (number > 0 && number <= 37) calc::tap(number);
    number = 0;
    if (lcd.adjust(c)) { activity = millis(); return; }
    if (c == 's') Serial.println(calc::save() ? "Salvo" : "Falha ou ocupado");
    if (c == 'p') Serial.println(calc::screen.status & calc::LowBattery
        ? "BAT: bateria baixa. Conecte o carregador."
        : "LBO sem alerta ou sensor ausente.");
    if (c == 'g') {
        for (auto &line : calc::screen.pixels) {
            for (int i = 0; i < 131; ++i)
                Serial.write(line[i/8] & (1 << (i%8)) ? '#' : ' ');
            Serial.println();
        }
    }
    if (c == '?' || c == '\n') {
        Frame f; f.render(); f.printSerial();
        Serial.printf("Heap %u, pilha livre minima %u\n", ESP.getFreeHeap(), uxTaskGetStackHighWaterMark(nullptr));
    }
    activity = millis();
}

void setup() {
    Serial.begin(115200);
    for (auto p : board::rows) {
        pinMode(p, OUTPUT_OPEN_DRAIN);
        digitalWrite(p, HIGH);
    }
    for (auto p : board::cols) pinMode(p, p >= 34 ? INPUT : INPUT_PULLUP);
    pinMode(board::lowBatteryPin, INPUT_PULLUP); // optional, high if unplugged
    lcd.begin();
    bool mounted = mountStorage();
    struct stat info;
    bool restore = mounted && stat(stateFile, &info) == 0;
    if (mounted && !restore && errno != ENOENT) mounted = false;
    calc::start(mounted ? stateFile : nullptr, restore);
    if (calc::screen.status & calc::StorageError) Serial.println("ERR FS: memoria somente em RAM");
    Serial.println("42S | IDs 1..37 separados por espacos. ? texto, g pixels, s salvar, p bateria, t teste, r girar, i inverter, b BGR, o margem");
    activity = millis();
}

void loop() {
    int key = keypad.update(scan(), millis());
    if (key != current) {
        if (current) calc::release();
        if (key) calc::press(key);
        current = key;
        activity = millis();
        Serial.printf("Tecla %d\n", key);
    }
    if (!current && Serial.available()) serialInput();
    calc::sampleBattery(digitalRead(board::lowBatteryPin) == LOW);
    calc::tick();
    if (!calc::idle()) activity = millis();
    if (millis() - beepAt > 500) calc::screen.status &= ~calc::Beep;
    if (!calc::alwaysOn() && millis() - activity >= board::sleepMs) {
        activity = millis();
        calc::sleep();
    }
    if (calc::screen.status & calc::Off) {
        suspend();
        return;
    }
    static uint32_t refreshAt;
    if (int32_t(millis() - refreshAt) >= 0) {
        lcd.refresh(calc::screen);
        refreshAt = millis() + 20;
    }
    delay(2);
}

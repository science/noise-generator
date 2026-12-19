// tempprobe — bench bring-up for a DS18B20 on the 1-Wire bus (GPIO22).
//
// Silent and radio-free: Bluetooth and Wi-Fi are never started, and the
// speaker amp enable (GPIO21) is held LOW as in every other build. It only
// prints to the USB serial port (115200):
//   - the idle level of the data line before 1-Wire starts (HIGH = pull-up
//     present; LOW = no pull-up, or the line is shorted to ground);
//   - every device found on the bus (ROM code, CRC check, family, and
//     whether it is wired for normal or "parasite" power);
//   - a reading from each DS18B20 every 5 s, in C and F, or why it failed;
//   - memory every 30 s: internal RAM free / lowest / largest block, and
//     PSRAM free. This is the radio-free baseline for the heap question.
// Rescans the bus whenever no device answers, so wires can be moved live.

#include <Arduino.h>
#include <OneWire.h>
#include <esp_heap_caps.h>

#include "ds18b20.h"

namespace {
constexpr int kPinPaEnable = 21;  // speaker amps: keep off
constexpr int kPinOneWire = 22;   // header IO22 (also the user LED)
constexpr int kMaxDevices = 4;
constexpr uint8_t kFamilyDs18b20 = 0x28;

OneWire bus(kPinOneWire);
uint8_t roms[kMaxDevices][8];
int deviceCount = 0;
uint32_t lastRead = 0, lastHeap = 0;

void printRom(const uint8_t* rom) {
    for (int i = 0; i < 8; ++i) Serial.printf("%02X%s", rom[i], i < 7 ? " " : "");
}

void printHeap() {
    Serial.printf("[heap] internal free %u KB, lowest %u KB, largest block %u KB | PSRAM free %u KB\n",
                  heap_caps_get_free_size(MALLOC_CAP_INTERNAL) >> 10,
                  heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) >> 10,
                  heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) >> 10,
                  heap_caps_get_free_size(MALLOC_CAP_SPIRAM) >> 10);
}

void scan() {
    deviceCount = 0;
    if (!bus.reset()) {
        Serial.println("[scan] no presence pulse: nothing answered on IO22 (check data wire, VCC, GND, pull-up)");
        return;
    }
    uint8_t rom[8];
    bus.reset_search();
    while (deviceCount < kMaxDevices && bus.search(rom)) {
        const bool crcOk = ds18b20Crc8(rom, 7) == rom[7];
        Serial.print("[scan] found ");
        printRom(rom);
        Serial.printf(" | ROM CRC %s | %s", crcOk ? "ok" : "BAD",
                      rom[0] == kFamilyDs18b20 ? "DS18B20" : "not a DS18B20");
        if (!crcOk || rom[0] != kFamilyDs18b20) {
            Serial.println(" (ignored)");
            continue;
        }
        bus.reset();
        bus.select(rom);
        bus.write(0xB4);  // read power supply: 0 = parasite (VCC not connected)
        Serial.printf(" | power: %s\n", bus.read_bit() ? "normal (VCC wired)" : "PARASITE (VCC not seen)");
        memcpy(roms[deviceCount++], rom, 8);
    }
    if (deviceCount == 0) Serial.println("[scan] presence pulse seen, but no DS18B20 found by search");
}

void readAll() {
    bus.reset();
    bus.skip();
    bus.write(0x44, 1);  // convert T on every device; keep the line driven high for parasite power
    delay(800);          // 12-bit conversion takes up to 750 ms
    bus.depower();
    for (int d = 0; d < deviceCount; ++d) {
        uint8_t s[9];
        bus.reset();
        bus.select(roms[d]);
        bus.write(0xBE);  // read scratchpad
        for (int i = 0; i < 9; ++i) s[i] = bus.read();
        const Ds18b20Reading r = ds18b20Decode(s);
        Serial.printf("[temp] #%d ", d);
        if (r.status == Ds18b20Status::Ok) {
            Serial.printf("%.2f C  %.2f F\n", r.celsius, celsiusToFahrenheit(r.celsius));
        } else {
            Serial.printf("FAILED: %s | bytes", ds18b20StatusName(r.status));
            for (int i = 0; i < 9; ++i) Serial.printf(" %02X", s[i]);
            Serial.println();
        }
    }
}
}  // namespace

void setup() {
    pinMode(kPinPaEnable, OUTPUT);
    digitalWrite(kPinPaEnable, LOW);
    Serial.begin(115200);
    delay(500);
    Serial.println("\n=== noise-generator tempprobe: DS18B20 on IO22, radios off ===");
    pinMode(kPinOneWire, INPUT);  // no internal pull: see what the board/sensor provides
    delay(5);
    Serial.printf("[bus] IO22 idle level with no internal pull-up: %s\n",
                  digitalRead(kPinOneWire) ? "HIGH (pull-up present)" : "LOW (no pull-up, or shorted)");
    printHeap();
    scan();
}

void loop() {
    const uint32_t now = millis();
    if (now - lastRead >= 5000) {
        lastRead = now;
        if (deviceCount == 0) scan();
        if (deviceCount > 0) readAll();
    }
    if (now - lastHeap >= 30000) {
        lastHeap = now;
        printHeap();
    }
    delay(20);
}

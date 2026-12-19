#include "ds18b20.h"

uint8_t ds18b20Crc8(const uint8_t* data, size_t len) {
    uint8_t crc = 0;
    for (size_t i = 0; i < len; ++i) {
        uint8_t b = data[i];
        for (int bit = 0; bit < 8; ++bit) {
            const bool mix = (crc ^ b) & 0x01;
            crc >>= 1;
            if (mix) crc ^= 0x8C;  // 0x31 reflected
            b >>= 1;
        }
    }
    return crc;
}

Ds18b20Reading ds18b20Decode(const uint8_t s[9]) {
    bool allFF = true, allZero = true;
    for (int i = 0; i < 9; ++i) {
        if (s[i] != 0xFF) allFF = false;
        if (s[i] != 0x00) allZero = false;
    }
    if (allFF) return {Ds18b20Status::NoDevice, 0};
    if (allZero) return {Ds18b20Status::BusLow, 0};
    if (ds18b20Crc8(s, 8) != s[8]) return {Ds18b20Status::CrcMismatch, 0};

    int16_t raw = int16_t(uint16_t(s[0]) | (uint16_t(s[1]) << 8));
    // Resolution = 9 + config bits 5-6; below 12 bits the lowest bits are undefined.
    const int resolution = 9 + ((s[4] >> 5) & 0x03);
    raw = int16_t(raw & ~((1 << (12 - resolution)) - 1));
    if (raw == 0x0550) return {Ds18b20Status::NotConverted, 0};
    return {Ds18b20Status::Ok, raw / 16.0f};
}

float celsiusToFahrenheit(float c) { return c * 9.0f / 5.0f + 32.0f; }

const char* ds18b20StatusName(Ds18b20Status s) {
    switch (s) {
        case Ds18b20Status::Ok: return "ok";
        case Ds18b20Status::NoDevice: return "no device";
        case Ds18b20Status::BusLow: return "bus stuck low";
        case Ds18b20Status::CrcMismatch: return "CRC mismatch";
        case Ds18b20Status::NotConverted: return "not converted (85 C)";
    }
    return "?";
}

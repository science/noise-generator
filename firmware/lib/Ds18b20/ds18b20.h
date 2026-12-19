// DS18B20 scratchpad decoding: pure logic, no Arduino, so it is tested on
// the host. The 1-Wire bus itself (OneWire library) lives in the device code.
//
// A DS18B20 answers "read scratchpad" with 9 bytes:
//   0-1  temperature, little-endian signed, 1/16 degC per count
//   2-3  alarm thresholds (unused here)
//   4    configuration: bits 5-6 = resolution (9-12 bit)
//   5-7  reserved
//   8    CRC-8 (Dallas/Maxim polynomial) of bytes 0-7
#pragma once

#include <stddef.h>
#include <stdint.h>

enum class Ds18b20Status {
    Ok,
    NoDevice,      // every byte 0xFF: nothing pulled the bus low
    BusLow,        // every byte 0x00: data line stuck low (shorted, or no pull-up)
    CrcMismatch,   // bytes corrupted on the wire
    NotConverted,  // 85.0 degC: the power-on value, a conversion never finished
};

struct Ds18b20Reading {
    Ds18b20Status status;
    float celsius;  // meaningful only when status == Ok
};

// CRC-8 as used by 1-Wire devices (x^8 + x^5 + x^4 + 1, reflected).
uint8_t ds18b20Crc8(const uint8_t* data, size_t len);

// Decode a 9-byte scratchpad.
Ds18b20Reading ds18b20Decode(const uint8_t scratchpad[9]);

float celsiusToFahrenheit(float c);

const char* ds18b20StatusName(Ds18b20Status s);

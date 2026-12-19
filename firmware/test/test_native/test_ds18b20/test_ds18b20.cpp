// Native tests for Ds18b20: scratchpad decoding and CRC.
// Temperature encodings are the examples in the Maxim DS18B20 datasheet
// (Table 1); the CRC vector is Maxim application note 27's worked example.

#include <unity.h>

#include <string.h>

#include "ds18b20.h"

void setUp() {}
void tearDown() {}

namespace {
// A scratchpad as a healthy 12-bit sensor would send it, with a valid CRC.
void pad(uint8_t out[9], uint16_t raw, uint8_t config = 0x7F) {
    const uint8_t p[8] = {uint8_t(raw & 0xFF), uint8_t(raw >> 8), 0x4B, 0x46, config, 0xFF, 0x0C, 0x10};
    memcpy(out, p, 8);
    out[8] = ds18b20Crc8(out, 8);
}
float decodeRaw(uint16_t raw, uint8_t config = 0x7F) {
    uint8_t s[9];
    pad(s, raw, config);
    Ds18b20Reading r = ds18b20Decode(s);
    TEST_ASSERT_EQUAL_INT((int)Ds18b20Status::Ok, (int)r.status);
    return r.celsius;
}
}  // namespace

static void test_crc_matches_maxim_an27_example() {
    // ROM 02 1C B8 01 00 00 00 has CRC A2.
    const uint8_t rom[7] = {0x02, 0x1C, 0xB8, 0x01, 0x00, 0x00, 0x00};
    TEST_ASSERT_EQUAL_HEX8(0xA2, ds18b20Crc8(rom, 7));
}

static void test_crc_over_data_plus_crc_is_zero() {
    uint8_t s[9];
    pad(s, 0x0191);
    TEST_ASSERT_EQUAL_HEX8(0x00, ds18b20Crc8(s, 9));
}

static void test_datasheet_temperatures() {
    TEST_ASSERT_EQUAL_FLOAT(125.0f, decodeRaw(0x07D0));
    TEST_ASSERT_EQUAL_FLOAT(25.0625f, decodeRaw(0x0191));
    TEST_ASSERT_EQUAL_FLOAT(10.125f, decodeRaw(0x00A2));
    TEST_ASSERT_EQUAL_FLOAT(0.5f, decodeRaw(0x0008));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, decodeRaw(0x0000));
    TEST_ASSERT_EQUAL_FLOAT(-0.5f, decodeRaw(0xFFF8));
    TEST_ASSERT_EQUAL_FLOAT(-10.125f, decodeRaw(0xFF5E));
    TEST_ASSERT_EQUAL_FLOAT(-25.0625f, decodeRaw(0xFE6F));
    TEST_ASSERT_EQUAL_FLOAT(-55.0f, decodeRaw(0xFC90));
}

static void test_lower_resolution_ignores_undefined_low_bits() {
    // At 9-bit resolution (config 0x1F) bits 0-2 are undefined; 0x0197
    // must read as 0x0190 = 25.0, not 25.4375.
    TEST_ASSERT_EQUAL_FLOAT(25.0f, decodeRaw(0x0197, 0x1F));
    // 10-bit (0x3F): bits 0-1 undefined.
    TEST_ASSERT_EQUAL_FLOAT(25.0f, decodeRaw(0x0193, 0x3F));
    // 11-bit (0x5F): bit 0 undefined.
    TEST_ASSERT_EQUAL_FLOAT(25.0f, decodeRaw(0x0191, 0x5F));
}

static void test_all_ff_is_no_device() {
    uint8_t s[9];
    memset(s, 0xFF, 9);
    TEST_ASSERT_EQUAL_INT((int)Ds18b20Status::NoDevice, (int)ds18b20Decode(s).status);
}

static void test_all_zero_is_bus_low_even_though_its_crc_passes() {
    uint8_t s[9];
    memset(s, 0x00, 9);  // crc8 of eight zeros is 0, so the CRC alone accepts it
    TEST_ASSERT_EQUAL_INT((int)Ds18b20Status::BusLow, (int)ds18b20Decode(s).status);
}

static void test_corrupted_byte_fails_crc() {
    uint8_t s[9];
    pad(s, 0x0191);
    s[0] ^= 0x04;
    TEST_ASSERT_EQUAL_INT((int)Ds18b20Status::CrcMismatch, (int)ds18b20Decode(s).status);
}

static void test_85_is_the_power_on_value_not_a_reading() {
    uint8_t s[9];
    pad(s, 0x0550);
    TEST_ASSERT_EQUAL_INT((int)Ds18b20Status::NotConverted, (int)ds18b20Decode(s).status);
}

static void test_fahrenheit() {
    TEST_ASSERT_EQUAL_FLOAT(32.0f, celsiusToFahrenheit(0.0f));
    TEST_ASSERT_EQUAL_FLOAT(68.0f, celsiusToFahrenheit(20.0f));
    TEST_ASSERT_EQUAL_FLOAT(-40.0f, celsiusToFahrenheit(-40.0f));
}

static void test_status_names() {
    TEST_ASSERT_EQUAL_STRING("ok", ds18b20StatusName(Ds18b20Status::Ok));
    TEST_ASSERT_EQUAL_STRING("no device", ds18b20StatusName(Ds18b20Status::NoDevice));
    TEST_ASSERT_EQUAL_STRING("bus stuck low", ds18b20StatusName(Ds18b20Status::BusLow));
    TEST_ASSERT_EQUAL_STRING("CRC mismatch", ds18b20StatusName(Ds18b20Status::CrcMismatch));
    TEST_ASSERT_EQUAL_STRING("not converted (85 C)", ds18b20StatusName(Ds18b20Status::NotConverted));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_crc_matches_maxim_an27_example);
    RUN_TEST(test_crc_over_data_plus_crc_is_zero);
    RUN_TEST(test_datasheet_temperatures);
    RUN_TEST(test_lower_resolution_ignores_undefined_low_bits);
    RUN_TEST(test_all_ff_is_no_device);
    RUN_TEST(test_all_zero_is_bus_low_even_though_its_crc_passes);
    RUN_TEST(test_corrupted_byte_fails_crc);
    RUN_TEST(test_85_is_the_power_on_value_not_a_reading);
    RUN_TEST(test_fahrenheit);
    RUN_TEST(test_status_names);
    return UNITY_END();
}

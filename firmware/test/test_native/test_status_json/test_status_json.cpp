// Native tests for StatusJson: the /status document.

#include <unity.h>

#include <math.h>
#include <string.h>

#include "status_json.h"

void setUp() {}
void tearDown() {}

namespace {
StatusSnapshot sample() {
    StatusSnapshot s{};
    s.device = "bedroom-noise";
    s.firmware = "0.4.0";
    s.uptimeS = 3600;
    s.tempHasValue = true;
    s.tempC = 21.1875f;
    s.tempAgeS = 12;
    s.tempFresh = true;
    s.tempLastRead = "ok";
    s.tempReads = 120;
    s.tempFailures = 1;
    s.noiseState = "night window";
    s.playing = true;
    s.tone = 4;
    s.toneName = "middle";
    s.volume = 40;
    s.btConnected = true;
    s.btConnects = 1;
    s.btDrops = 0;
    s.wifiConnected = true;
    s.wifiRssi = -49;
    s.internalFreeKb = 100;
    s.internalMinKb = 97;
    s.psramFreeKb = 4036;
    return s;
}
char buf[1024];
}  // namespace

static void test_full_document() {
    const size_t n = statusJson(sample(), buf, sizeof buf);
    TEST_ASSERT_EQUAL_UINT(strlen(buf), n);
    TEST_ASSERT_EQUAL_STRING(
        "{\"device\":\"bedroom-noise\",\"firmware\":\"0.4.0\",\"uptime_s\":3600,"
        "\"temperature\":{\"fresh\":true,\"celsius\":21.19,\"fahrenheit\":70.14,\"age_s\":12,"
        "\"last_read\":\"ok\",\"reads\":120,\"failures\":1},"
        "\"noise\":{\"state\":\"night window\",\"playing\":true,\"tone\":4,\"tone_name\":\"middle\",\"volume\":40},"
        "\"bluetooth\":{\"connected\":true,\"connects\":1,\"drops\":0},"
        "\"wifi\":{\"connected\":true,\"rssi\":-49},"
        "\"memory\":{\"internal_free_kb\":100,\"internal_min_kb\":97,\"psram_free_kb\":4036}}",
        buf);
}

static void test_no_reading_yet_is_null_not_zero() {
    StatusSnapshot s = sample();
    s.tempHasValue = false;
    s.tempFresh = false;
    s.tempLastRead = "no device";
    statusJson(s, buf, sizeof buf);
    TEST_ASSERT_NOT_NULL(strstr(buf,
        "\"temperature\":{\"fresh\":false,\"celsius\":null,\"fahrenheit\":null,\"age_s\":null,"
        "\"last_read\":\"no device\""));
}

static void test_non_finite_temperature_is_null() {
    StatusSnapshot s = sample();
    s.tempC = NAN;
    statusJson(s, buf, sizeof buf);
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"celsius\":null,\"fahrenheit\":null"));
    TEST_ASSERT_NULL(strstr(buf, "nan"));
    s.tempC = INFINITY;
    statusJson(s, buf, sizeof buf);
    TEST_ASSERT_NULL(strstr(buf, "inf"));
}

static void test_negative_temperature() {
    StatusSnapshot s = sample();
    s.tempC = -10.5f;  // not a rounding tie (-10.125 would round half-to-even)
    statusJson(s, buf, sizeof buf);
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"celsius\":-10.50,\"fahrenheit\":13.10"));
}

static void test_strings_are_escaped() {
    StatusSnapshot s = sample();
    s.noiseState = "say \"hi\"\\\n";
    statusJson(s, buf, sizeof buf);
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"state\":\"say \\\"hi\\\"\\\\\\n\""));
}

static void test_null_strings_become_empty() {
    StatusSnapshot s = sample();
    s.toneName = nullptr;
    s.tempLastRead = nullptr;
    statusJson(s, buf, sizeof buf);
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"tone_name\":\"\""));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"last_read\":\"\""));
}

static void test_wifi_down_has_null_rssi() {
    StatusSnapshot s = sample();
    s.wifiConnected = false;
    statusJson(s, buf, sizeof buf);
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"wifi\":{\"connected\":false,\"rssi\":null}"));
}

static void test_too_small_buffer_writes_nothing() {
    char small[64];
    memset(small, 'x', sizeof small);
    TEST_ASSERT_EQUAL_UINT(0, statusJson(sample(), small, sizeof small));
    TEST_ASSERT_EQUAL_CHAR(0, small[0]);
}

static void test_escape_control_characters() {
    char out[64];
    TEST_ASSERT_EQUAL_UINT(11, jsonEscape("a\tb\x01" "c", out, sizeof out));  // a \t b \u0001 c
    TEST_ASSERT_EQUAL_STRING("a\\tb\\u0001c", out);
}

static void test_escape_refuses_to_truncate() {
    char out[4];
    TEST_ASSERT_EQUAL_UINT(0, jsonEscape("abcdef", out, sizeof out));
    TEST_ASSERT_EQUAL_STRING("", out);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_full_document);
    RUN_TEST(test_no_reading_yet_is_null_not_zero);
    RUN_TEST(test_non_finite_temperature_is_null);
    RUN_TEST(test_negative_temperature);
    RUN_TEST(test_strings_are_escaped);
    RUN_TEST(test_null_strings_become_empty);
    RUN_TEST(test_wifi_down_has_null_rssi);
    RUN_TEST(test_too_small_buffer_writes_nothing);
    RUN_TEST(test_escape_control_characters);
    RUN_TEST(test_escape_refuses_to_truncate);
    return UNITY_END();
}

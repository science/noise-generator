// The board's /status document: pure logic, host-tested.
//
// One flat-ish JSON object, grouped by subsystem, units in the key names.
// Missing or non-finite numbers are written as null (never NaN, which is not
// JSON). Strings are escaped. The output is either complete or not written
// at all: statusJson() returns 0 rather than truncating.
#pragma once

#include <stddef.h>
#include <stdint.h>

struct StatusSnapshot {
    const char* device;
    const char* firmware;
    uint32_t uptimeS;

    bool tempHasValue;     // false -> celsius/fahrenheit/age_s are null
    float tempC;
    uint32_t tempAgeS;
    bool tempFresh;
    const char* tempLastRead;  // outcome of the latest read attempt
    uint32_t tempReads, tempFailures;

    const char* noiseState;
    bool playing;
    int tone;
    const char* toneName;
    int volume;

    bool btConnected;
    uint32_t btConnects, btDrops;

    bool wifiConnected;
    int wifiRssi;

    uint32_t internalFreeKb, internalMinKb, psramFreeKb;
};

// Escapes `in` (nullptr = "") for use inside a JSON string. Returns the
// length written, or 0 with out[0] = 0 if it does not fit.
size_t jsonEscape(const char* in, char* out, size_t cap);

size_t statusJson(const StatusSnapshot& s, char* out, size_t cap);

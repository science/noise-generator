// Bedside temperature bookkeeping: pure logic, host-tested.
//
// The sensor is read every 30 s. A failed read must not erase the last good
// value, but the value must not be trusted forever either: it is "fresh"
// only while the last GOOD reading is younger than kFreshMs. Home Assistant
// treats a not-fresh reading as unavailable. Times are millis(); the
// arithmetic is wrap-safe (millis() wraps after 49.7 days).
#pragma once

#include <stdint.h>

#include "ds18b20.h"

class TempTracker {
public:
    static constexpr uint32_t kFreshMs = 120000;  // 4 missed 30-s reads

    void record(const Ds18b20Reading& r, uint32_t nowMs);

    bool hasValue() const { return hasValue_; }
    float celsius() const { return celsius_; }             // last good value
    uint32_t ageMs(uint32_t nowMs) const;                  // since last good; 0 if none
    bool fresh(uint32_t nowMs) const;
    Ds18b20Status lastStatus() const { return lastStatus_; }  // of the latest attempt
    uint32_t reads() const { return reads_; }
    uint32_t failures() const { return failures_; }

private:
    bool hasValue_ = false;
    float celsius_ = 0;
    uint32_t goodAtMs_ = 0;
    Ds18b20Status lastStatus_ = Ds18b20Status::NoDevice;
    uint32_t reads_ = 0, failures_ = 0;
};

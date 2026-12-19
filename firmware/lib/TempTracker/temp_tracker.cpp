#include "temp_tracker.h"

void TempTracker::record(const Ds18b20Reading& r, uint32_t nowMs) {
    ++reads_;
    lastStatus_ = r.status;
    if (r.status != Ds18b20Status::Ok) {
        ++failures_;
        return;
    }
    hasValue_ = true;
    celsius_ = r.celsius;
    goodAtMs_ = nowMs;
}

uint32_t TempTracker::ageMs(uint32_t nowMs) const { return hasValue_ ? nowMs - goodAtMs_ : 0; }

bool TempTracker::fresh(uint32_t nowMs) const { return hasValue_ && ageMs(nowMs) < kFreshMs; }

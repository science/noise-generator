#include "status_json.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>

size_t jsonEscape(const char* in, char* out, size_t cap) {
    if (!cap) return 0;
    size_t n = 0;
    auto put = [&](const char* s, size_t len) {
        if (n + len >= cap) return false;
        for (size_t i = 0; i < len; ++i) out[n++] = s[i];
        return true;
    };
    for (const char* p = in ? in : ""; *p; ++p) {
        const unsigned char c = static_cast<unsigned char>(*p);
        char tmp[8];
        bool ok;
        if (c == '"') ok = put("\\\"", 2);
        else if (c == '\\') ok = put("\\\\", 2);
        else if (c == '\n') ok = put("\\n", 2);
        else if (c == '\r') ok = put("\\r", 2);
        else if (c == '\t') ok = put("\\t", 2);
        else if (c < 0x20) {
            snprintf(tmp, sizeof tmp, "\\u%04x", c);
            ok = put(tmp, 6);
        } else {
            tmp[0] = static_cast<char>(c);
            ok = put(tmp, 1);
        }
        if (!ok) {
            out[0] = 0;
            return 0;
        }
    }
    out[n] = 0;
    return n;
}

namespace {
// Appends formatted text; once anything fails to fit, every later call is a no-op.
struct Writer {
    char* out;
    size_t cap;
    size_t n = 0;
    bool ok = true;

    void add(const char* fmt, ...) {
        if (!ok) return;
        va_list ap;
        va_start(ap, fmt);
        const int m = vsnprintf(out + n, cap - n, fmt, ap);
        va_end(ap);
        if (m < 0 || n + m >= cap) ok = false;
        else n += m;
    }
    void str(const char* key, const char* value) {
        char esc[160];
        if (!jsonEscape(value, esc, sizeof esc) && value && *value) esc[0] = 0;
        add("\"%s\":\"%s\"", key, esc);
    }
    void boolean(const char* key, bool v) { add("\"%s\":%s", key, v ? "true" : "false"); }
    void u32(const char* key, uint32_t v) { add("\"%s\":%lu", key, (unsigned long)v); }
    void i32(const char* key, int v) { add("\"%s\":%d", key, v); }
    void num2(const char* key, bool present, float v) {
        if (present && isfinite(v)) add("\"%s\":%.2f", key, (double)v);
        else add("\"%s\":null", key);
    }
};
}  // namespace

size_t statusJson(const StatusSnapshot& s, char* out, size_t cap) {
    if (!cap) return 0;
    Writer w{out, cap};
    const bool t = s.tempHasValue && isfinite(s.tempC);
    w.add("{");
    w.str("device", s.device);
    w.add(",");
    w.str("firmware", s.firmware);
    w.add(",");
    w.u32("uptime_s", s.uptimeS);

    w.add(",\"temperature\":{");
    w.boolean("fresh", s.tempFresh && t);
    w.add(",");
    w.num2("celsius", t, s.tempC);
    w.add(",");
    w.num2("fahrenheit", t, s.tempC * 9.0f / 5.0f + 32.0f);
    w.add(",");
    if (t) w.u32("age_s", s.tempAgeS);
    else w.add("\"age_s\":null");
    w.add(",");
    w.str("last_read", s.tempLastRead);
    w.add(",");
    w.u32("reads", s.tempReads);
    w.add(",");
    w.u32("failures", s.tempFailures);

    w.add("},\"noise\":{");
    w.str("state", s.noiseState);
    w.add(",");
    w.boolean("playing", s.playing);
    w.add(",");
    w.i32("tone", s.tone);
    w.add(",");
    w.str("tone_name", s.toneName);
    w.add(",");
    w.i32("volume", s.volume);

    w.add("},\"bluetooth\":{");
    w.boolean("connected", s.btConnected);
    w.add(",");
    w.u32("connects", s.btConnects);
    w.add(",");
    w.u32("drops", s.btDrops);

    w.add("},\"wifi\":{");
    w.boolean("connected", s.wifiConnected);
    w.add(",");
    if (s.wifiConnected) w.i32("rssi", s.wifiRssi);
    else w.add("\"rssi\":null");

    w.add("},\"memory\":{");
    w.u32("internal_free_kb", s.internalFreeKb);
    w.add(",");
    w.u32("internal_min_kb", s.internalMinKb);
    w.add(",");
    w.u32("psram_free_kb", s.psramFreeKb);
    w.add("}}");

    if (!w.ok) {
        out[0] = 0;
        return 0;
    }
    return w.n;
}

// coexspike — can Wi-Fi and Bluetooth audio run together on this board?
//
// Measures internal RAM while BOTH radios are up, the thing v0.2.0 found too
// tight (37 KB free, 17 KB lowest). The same source builds twice:
//   coexspike        — the stock prebuilt Arduino framework (baseline)
//   coexspike_tuned  — the framework recompiled with a custom sdkconfig that
//                      moves Bluetooth / Wi-Fi / TCP buffers into PSRAM and
//                      trims unused Bluetooth profiles (platformio.ini).
//
// What it does: amp off; joins Wi-Fi; opens TCP port 2324, where each
// connection gets one status line (so a host can poll it and add network
// load); then starts A2DP to BT_SINK_ADDR_DESK (.env; never the bedroom) and
// streams pure SILENCE: every sample is zero. It never generates noise.
// Prints the heap every 5 s: internal free / lowest-ever / largest block,
// PSRAM free, plus link states.

#include <Arduino.h>
#include <BluetoothA2DPSource.h>
#include <WiFi.h>
#include <esp_heap_caps.h>

#ifndef BT_SINK_ADDR_DESK
#error "coexspike needs BT_SINK_ADDR_DESK in firmware/.env (the desk speaker)"
#endif

namespace {
constexpr int kPinPaEnable = 21;
BluetoothA2DPSource a2dp;
WiFiServer statusServer(2324);
esp_bd_addr_t sinkAddr;
volatile bool btConnected = false;
volatile uint32_t framesOut = 0;

int32_t silence(Frame* frames, int32_t count) {
    memset(frames, 0, sizeof(Frame) * count);
    framesOut += count;
    return count;
}

void onConnectionState(esp_a2d_connection_state_t state, void*) {
    const char* names[] = {"disconnected", "connecting", "connected", "disconnecting"};
    Serial.printf("[a2dp] %s\n", state <= 3 ? names[state] : "?");
    btConnected = state == ESP_A2D_CONNECTION_STATE_CONNECTED;
}

bool parseAddr(const char* s, esp_bd_addr_t out) {
    unsigned b[6];
    if (sscanf(s, "%x:%x:%x:%x:%x:%x", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]) != 6) return false;
    for (int i = 0; i < 6; ++i) out[i] = static_cast<uint8_t>(b[i]);
    return true;
}

String status() {
    char buf[220];
    snprintf(buf, sizeof buf,
             "t=%lus internal free %u KB lowest %u KB largest %u KB | PSRAM free %u KB | wifi %s rssi %d | a2dp %s frames %lu",
             millis() / 1000, heap_caps_get_free_size(MALLOC_CAP_INTERNAL) >> 10,
             heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) >> 10,
             heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) >> 10,
             heap_caps_get_free_size(MALLOC_CAP_SPIRAM) >> 10,
             WiFi.status() == WL_CONNECTED ? "up" : "DOWN", WiFi.RSSI(),
             btConnected ? "connected" : "not connected", (unsigned long)framesOut);
    return String(buf);
}

void heapLine(const char* stage) { Serial.printf("[heap] %-22s %s\n", stage, status().c_str()); }
}  // namespace

void setup() {
    pinMode(kPinPaEnable, OUTPUT);
    digitalWrite(kPinPaEnable, LOW);
    Serial.begin(115200);
    delay(500);
#ifdef COEX_TUNED
    Serial.println("\n=== coexspike (TUNED framework) ===");
#else
    Serial.println("\n=== coexspike (stock framework) ===");
#endif
    heapLine("boot");

    WiFi.mode(WIFI_STA);
    WiFi.setHostname("noise-coexspike");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    for (uint32_t t0 = millis(); WiFi.status() != WL_CONNECTED && millis() - t0 < 20000;) delay(100);
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.begin(WIFI_SSID_FALLBACK, WIFI_PASSWORD);
        for (uint32_t t0 = millis(); WiFi.status() != WL_CONNECTED && millis() - t0 < 20000;) delay(100);
    }
    Serial.printf("[wifi] %s ip %s\n", WiFi.status() == WL_CONNECTED ? "connected" : "FAILED",
                  WiFi.localIP().toString().c_str());
    statusServer.begin();
    heapLine("wifi up");

    if (!parseAddr(BT_SINK_ADDR_DESK, sinkAddr)) {
        Serial.println("[coex] BT_SINK_ADDR_DESK malformed — halting before Bluetooth");
        while (true) delay(1000);
    }
    Serial.printf("[a2dp] target %s (desk)\n", BT_SINK_ADDR_DESK);
    a2dp.set_local_name("noise-coexspike");
    a2dp.set_on_connection_state_changed(onConnectionState);
    a2dp.set_auto_reconnect(sinkAddr, 1000000);  // effectively never give up, as the app does
    a2dp.set_data_callback_in_frames(silence);
    a2dp.start();
    heapLine("bluetooth started");
}

void loop() {
    static uint32_t last = 0;
    WiFiClient c = statusServer.available();
    if (c) {
        c.println(status());
        c.stop();
    }
    if (millis() - last >= 5000) {
        last = millis();
        heapLine(btConnected ? "both up" : "wifi up, bt waiting");
    }
    delay(10);
}

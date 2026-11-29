// Windows Media Player's link to the app — see media_net.h.

#include "media_net.h"
#include "photos.h"
#include <Arduino.h>
#include <WiFiClient.h>
#include <ESP8266HTTPClient.h>
#include <new>

namespace {

constexpr uint16_t kTimeoutMs = 3000, kFrameTimeoutMs = 1500;

// One kept-alive connection while a video plays (~1 KB with its buffers): on the heap, gone with hangUp().
struct Conn { WiFiClient client; HTTPClient http; };
Conn* s_conn = nullptr;

bool path(char* out, size_t n, PGM_P what) {
    const PhotoSource::Source& src = Photos::source();
    if (!src.set) return false;
    char w[24];
    strncpy_P(w, what, sizeof(w));
    w[sizeof(w) - 1] = 0;
    snprintf_P(out, n, PSTR("/v/%s/%s"), src.key, w);
    return true;
}

uint32_t num(const String& v) { return (uint32_t)strtoul(v.c_str(), nullptr, 10); }

}  // namespace

namespace MediaNet {

bool ready() { return Photos::source().set; }

bool list(MediaCore::State& s) {
    char p[64];
    if (!path(p, sizeof(p), PSTR("list"))) return false;
    WiFiClient client;
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.setReuse(false);
    const PhotoSource::Source& src = Photos::source();
    if (!http.begin(client, src.host, src.port, p)) return false;
    const int code = http.GET();
    if (code != 200) { http.end(); return false; }
    const int len = http.getSize();
    if (len == 0) {   // the phone's library is empty: an answer, not a failure
        http.end();
        MediaCore::parseList(s, "");
        return true;
    }
    if (len < 0 || len > 2048) { http.end(); return false; }
    char* buf = (char*)malloc((size_t)len + 1);
    if (!buf) { http.end(); return false; }
    WiFiClient* in = http.getStreamPtr();
    int got = 0;
    const uint32_t t0 = millis();
    while (in && got < len && millis() - t0 < kTimeoutMs) {
        const int a = in->available();
        if (a <= 0) { if (!in->connected()) break; delay(1); continue; }
        got += in->read((uint8_t*)buf + got, (size_t)min(a, len - got));
    }
    http.end();
    buf[got] = 0;
    const bool ok = got == len;
    if (ok) MediaCore::parseList(s, buf);
    free(buf);
    return ok;
}

bool cmd(const char* what, int id, int32_t pos, int v, int on) {
    char p[112];
    if (!path(p, sizeof(p), PSTR("cmd"))) return false;
    size_t k = strlen(p);
    k += snprintf_P(p + k, sizeof(p) - k, PSTR("?do=%s"), what);
    if (id >= 0) k += snprintf_P(p + k, sizeof(p) - k, PSTR("&id=%d"), id);
    if (pos >= 0) k += snprintf_P(p + k, sizeof(p) - k, PSTR("&pos=%ld"), (long)pos);
    if (v >= 0) k += snprintf_P(p + k, sizeof(p) - k, PSTR("&v=%d"), v);
    if (on >= 0) snprintf_P(p + k, sizeof(p) - k, PSTR("&on=%d"), on);
    WiFiClient client;
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.setReuse(false);
    const PhotoSource::Source& src = Photos::source();
    if (!http.begin(client, src.host, src.port, p)) return false;
    const int code = http.GET();
    http.end();
    return code == 200;
}

int frame(MediaCore::State& s, uint8_t*& buf, size_t& len, bool peek) {
    buf = nullptr;
    len = 0;
    char p[64];
    if (!path(p, sizeof(p), peek ? PSTR("frame?peek=1") : PSTR("frame"))) return -1;
    if (!s_conn) {
        s_conn = new (std::nothrow) Conn;
        if (!s_conn) return -1;
        s_conn->http.setReuse(true);   // keep-alive: no TCP handshake per frame
        s_conn->http.setTimeout(kFrameTimeoutMs);
    }
    HTTPClient& http = s_conn->http;
    const PhotoSource::Source& src = Photos::source();
    if (!http.begin(s_conn->client, src.host, src.port, p)) { hangUp(); return -1; }
    static const char* kHeaders[] = {"X-State", "X-Id", "X-Pos", "X-Dur", "X-Buffer"};
    http.collectHeaders(kHeaders, 5);
    const int code = http.GET();
    if (code != 200 && code != 204) { hangUp(); return -1; }
    s.play = MediaCore::stateOf(http.header("X-State").c_str());
    const int idx = MediaCore::indexOf(s, (uint16_t)num(http.header("X-Id")));
    if (idx >= 0) s.cur = (int8_t)idx;
    s.posMs = num(http.header("X-Pos"));
    s.durMs = num(http.header("X-Dur"));
    s.buffer = (uint8_t)num(http.header("X-Buffer"));
    if (code == 204) { http.end(); return 0; }
    const int n = http.getSize();
    if (n <= 0 || (size_t)n > MediaCore::kMaxFrameBytes) { hangUp(); return -1; }
    uint8_t* b = (uint8_t*)malloc((size_t)n);
    if (!b) { http.end(); return -1; }
    WiFiClient* in = http.getStreamPtr();
    int got = 0;
    uint32_t last = millis();
    while (in && got < n) {
        const int a = in->available();
        if (a <= 0) {
            if (!in->connected() || millis() - last > kFrameTimeoutMs) break;
            delay(0);
            continue;
        }
        got += in->read(b + got, (size_t)min(a, n - got));
        last = millis();
    }
    http.end();   // with setReuse(true) the socket stays open for the next frame
    if (got != n || b[0] != 0xFF || b[1] != 0xD8) { free(b); hangUp(); return -1; }
    buf = b;
    len = (size_t)n;
    return 1;
}

void hangUp() {
    if (!s_conn) return;
    s_conn->http.end();
    s_conn->client.stop();
    delete s_conn;
    s_conn = nullptr;
}

}  // namespace MediaNet

#include "api.h"
#include "display.h"
#include "usage_parse.h"
#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <ArduinoJson.h>

String Api::formatCountdown(time_t t) {
    time_t now = time(nullptr);
    if (now < 1000000000L) return "--";                 // clock not synced yet
    if (t <= 0) return "--";                            // reset not known yet (still loading)
    char b[12]; TimeUtil::countdown((long)(t - now), b, sizeof(b));
    return b;
}

bool Api::isStale(time_t lastOk, const Settings& s) {
    time_t now = time(nullptr);
    if (lastOk <= 0 || now < 1000000000L) return false;
    long limit = (long)s.refreshMin * 60L * 3L;
    if (limit < 15L * 60L) limit = 15L * 60L;
    return (long)(now - lastOk) > limit;
}

void Api::staleText(time_t lastOk, const Settings& s, char* buf, size_t n) {
    if (!isStale(lastOk, s)) { if (n) buf[0] = '\0'; return; }
    char d[8]; TimeUtil::shortDuration((long)(time(nullptr) - lastOk), d, sizeof(d));
    snprintf_P(buf, n, PSTR("CŨ %s"), d);
}




// ── shared TLS GET ───────────────────────────────────────────────────────────
//
// ESP8266 BearSSL is memory-hungry. A fresh client per request; the body is
// streamed straight into a filtered ArduinoJson parse, so the full payload is
// never held in RAM.

static Api::TlsResult tlsGetStreamOnce(const char* url,
                                       const std::function<void(HTTPClient&)>& addHeaders,
                                       const std::function<bool(Stream&)>& onBody) {
    Api::TlsResult r;
    BearSSL::WiFiClientSecure sc;
    sc.setInsecure();
    sc.setBufferSizes(4096, 1024);                      // 4K rx (cert chain), 1K tx
    HTTPClient http;
    http.useHTTP10(true);                               // no chunked encoding → streamable
    http.setTimeout(15000);
    if (!http.begin(sc, url)) {
        Serial.printf_P(PSTR("[tls] http.begin failed, heap=%u, maxblk=%u\n"), ESP.getFreeHeap(), ESP.getMaxFreeBlockSize());
        r.code = -2;                                    // -2 = begin() failed (URL/TLS init)
        return r;
    }
    static const char* kHeaders[] = {"Retry-After"};
    http.collectHeaders(kHeaders, 1);
    addHeaders(http);
    r.code = http.GET();                                // negative = HTTPClient error
    Serial.printf_P(PSTR("[tls] GET → %d, heap=%u, maxblk=%u\n"), r.code, ESP.getFreeHeap(), ESP.getMaxFreeBlockSize());
    r.retryAfter = FetchPolicy::retryAfterSec(http.header("Retry-After").c_str(), time(nullptr));
    if (r.code == HTTP_CODE_OK) {
        r.parsed = onBody(http.getStream());
    } else if (r.code == 401 || r.code == 403) {
        // A JSON API answering with markup means an edge (Cloudflare) is
        // challenging this device — not the provider rejecting the key.
        Stream& s = http.getStream();
        uint32_t until = millis() + 2000;
        while (millis() < until) {
            int c = s.read();
            if (c < 0) { if (!http.connected()) break; delay(5); continue; }
            if (c == ' ' || c == '\n' || c == '\r' || c == '\t') continue;
            r.markup = (c == '<');
            break;
        }
    }
    http.end();
    return r;
}

// Wraps the single attempt with one auto-retry on transient connection
// failures. BearSSL handshakes on ESP8266 fail ~5-10% of the time under heap
// pressure; a brief retry after teardown recovers most. HTTP errors (4xx/5xx)
// are not retried here — the per-source backoff owns that.
Api::TlsResult Api::tlsGetStream(const char* url,
                                 const std::function<void(HTTPClient&)>& addHeaders,
                                 const std::function<bool(Stream&)>& onBody) {
    // Free the VLW font cache (~2-5 KB) and let the heap settle before BearSSL
    // alloc — TLS 1.2 handshake needs ~25 KB peak and ESP8266 is tight.
    Display::releaseFont();
    yield(); delay(20);
    Serial.printf_P(PSTR("[tls] heap=%u maxblk=%u url=%s\n"), ESP.getFreeHeap(), ESP.getMaxFreeBlockSize(), url);

    TlsResult r = tlsGetStreamOnce(url, addHeaders, onBody);
    if (r.code < 0) {
        Serial.printf_P(PSTR("[tls] retry after %d ...\n"), r.code);
        yield(); delay(200);
        r = tlsGetStreamOnce(url, addHeaders, onBody);
        Serial.printf_P(PSTR("[tls] retry → %d\n"), r.code);
    }
    return r;
}

// ── Per-source policy + telemetry ────────────────────────────────────────────

static FetchPolicy::State s_claudePol;
static int  s_dbgClaudeHttp = 0;
static char s_dbgClaudeParse[24] = "";

namespace Api {
    const FetchPolicy::State& claudePolicy() { return s_claudePol; }
    int  lastClaudeHttp()         { return s_dbgClaudeHttp; }
    const char* lastClaudeParse() { return s_dbgClaudeParse; }
}

// FNV-1a — detects a changed credential without keeping a second copy of it.
static uint32_t hashStr(const String& s) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < s.length(); i++) { h ^= (uint8_t)s[i]; h *= 16777619u; }
    return h;
}

bool Api::refreshCred(const Settings& s, ClaudeData& cl) {
    // A newly pasted credential starts with a clean slate: no latched verdict
    // from the old one.
    static bool     s_seeded = false;
    static uint32_t s_clHash = 0;
    bool changed = false;
    uint32_t h = hashStr(s.claudeKey);
    if (!s_seeded || h != s_clHash) {
        changed |= s_seeded;
        s_clHash = h; s_claudePol = FetchPolicy::State(); cl.err[0] = '\0';
    }
    s_seeded = true;
    time_t now = time(nullptr);
    cl.cred = CredState::derive(!s.claudeKey.isEmpty(),  s_claudePol, 0,         now, cl.valid);
    return changed;
}

// Record a failure against a source. Stays quiet (keep stale data, or a
// neutral loading state on cold boot) until the policy says to surface it.
// Credential problems surface through `cred`, not `err` — err[] is only for
// network/upstream failures ("Offline", "HTTP 503").
template <class D>
static bool failSource(FetchPolicy::State& pol, D& out, const Api::TlsResult& r,
                       const char* err, const char* tag) {
    FetchPolicy::onFailure(pol, r.code, r.retryAfter, r.markup);
    Serial.printf_P(PSTR("[%s] fail (%s) streak=%u auth=%u blocked=%u wait=%us\n"), tag, err,
                    pol.fails, pol.authLatched, pol.blockedStreak, (unsigned)pol.waitS);
    bool credIssue = pol.authLatched || FetchPolicy::blocked(pol);
    if (credIssue || !FetchPolicy::shouldSurface(pol)) {
        out.err[0] = '\0';
        return false;
    }
    strncpy(out.err, err, sizeof(out.err) - 1);
    out.err[sizeof(out.err) - 1] = '\0';
    return false;
}

static void transportErr(int code, char* e, size_t n) {
    if (code < 0) snprintf_P(e, n, PSTR("Mất mạng"));
    else          snprintf_P(e, n, PSTR("HTTP %d"), code);
}

template <class D>
static void okSource(FetchPolicy::State& pol, D& out) {
    FetchPolicy::onSuccess(pol, time(nullptr));
    out.err[0] = '\0';
    out.valid = true;
    out.lastOk = pol.lastOk;
}

// ── Claude ───────────────────────────────────────────────────────────────────

// The org id of the key it was fetched with. Fixed storage, never the heap:
// Strings set after the first TLS fetch landed in the middle of the block TLS
// had just freed, splitting it for later handshakes (L-4).
// The key itself is not copied — only its FNV-1a hash.
static char     s_cachedOrgId[40] = "";
static uint32_t s_cachedOrgKey    = 0;

static uint32_t keyHash(const String& k) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < k.length(); i++) h = (h ^ (uint8_t)k[i]) * 16777619u;
    return h ? h : 1;
}
static bool orgCachedFor(const String& key) { return s_cachedOrgId[0] && s_cachedOrgKey == keyHash(key); }

static void claudeHeaders(HTTPClient& h, const String& key) {
    h.addHeader("Cookie",     "sessionKey=" + key);
    h.addHeader(F("Accept"),     F("application/json"));
    h.addHeader(F("User-Agent"), F("Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7)"));
    h.addHeader(F("Referer"),    F("https://claude.ai"));
    h.addHeader(F("Origin"),     F("https://claude.ai"));
}

// orgId set on success. The org list is large (each org carries
// capabilities/billing metadata) — a filter keeps only [0].uuid.
static Api::TlsResult fetchClaudeOrg(const String& key, char* orgId, size_t n) {
    if (orgCachedFor(key)) {
        strncpy(orgId, s_cachedOrgId, n - 1); orgId[n - 1] = 0;
        Api::TlsResult r; r.code = 200; r.parsed = true;
        return r;
    }
    Api::TlsResult r = Api::tlsGetStream(String(F("https://claude.ai/api/organizations")).c_str(),
        [&](HTTPClient& h){ claudeHeaders(h, key); },
        [&](Stream& body) {
            JsonDocument filter;
            filter[0]["uuid"] = true;
            JsonDocument doc;
            DeserializationError e = deserializeJson(doc, body, DeserializationOption::Filter(filter));
            if (e) { Serial.printf_P(PSTR("[claude] org parse: %s\n"), e.c_str()); return false; }
            const char* uuid = doc[0]["uuid"] | "";
            if (!*uuid) return false;
            strncpy(orgId, uuid, n - 1); orgId[n - 1] = 0;
            return true;
        });
    if (r.code == 200 && r.parsed) {
        strncpy(s_cachedOrgId, orgId, sizeof(s_cachedOrgId) - 1);
        s_cachedOrgId[sizeof(s_cachedOrgId) - 1] = 0;
        s_cachedOrgKey = keyHash(key);
    }
    return r;
}

bool Api::fetchClaude(const Settings& s, ClaudeData& out) {
    if (s.claudeKey.isEmpty()) return false;

    char orgId[40] = "";
    bool wasCached = orgCachedFor(s.claudeKey);
    TlsResult r = fetchClaudeOrg(s.claudeKey, orgId, sizeof(orgId));
    s_dbgClaudeHttp = r.code;
    if (r.code != 200) {
        snprintf(s_dbgClaudeParse, sizeof(s_dbgClaudeParse), r.markup ? "org-markup" : "org-no-200");
        char e[24]; transportErr(r.code, e, sizeof(e));
        return failSource(s_claudePol, out, r, e, "claude");
    }
    if (!r.parsed) {
        TlsResult p; p.code = 0;
        return failSource(s_claudePol, out, p, "No org", "claude");
    }
    if (!wasCached) { yield(); delay(150); }

    // `cedar_ember=1` is the query the claude.ai usage page itself sends;
    // without it the response omits the limit-reset grants.
    String url = String(F("https://claude.ai/api/organizations/")) + orgId + F("/usage?cedar_ember=1");
    ClaudeData next = out;
    r = tlsGetStream(url.c_str(),
        [&](HTTPClient& h){ claudeHeaders(h, s.claudeKey); },
        [&](Stream& body) {
            JsonDocument filter;
            UsageParse::claudeFilter(filter);
            JsonDocument doc;
            DeserializationError e = deserializeJson(doc, body, DeserializationOption::Filter(filter));
            strncpy(s_dbgClaudeParse, e.c_str(), sizeof(s_dbgClaudeParse) - 1);
            if (e) {
                Serial.printf_P(PSTR("[claude] usage parse: %s (heap=%u maxblk=%u)\n"), e.c_str(),
                              ESP.getFreeHeap(), ESP.getMaxFreeBlockSize());
                return false;
            }
            if (!UsageParse::claude(doc.as<JsonVariantConst>(), next)) {
                snprintf_P(s_dbgClaudeParse, sizeof(s_dbgClaudeParse), PSTR("no windows"));
                return false;
            }
            return true;
        });
    s_dbgClaudeHttp = r.code;
    if ((r.code == 401 || r.code == 403) && !r.markup) {
        // A dead session can also invalidate the cached org; re-discover next time.
        s_cachedOrgId[0] = 0;
    }
    if (r.code != 200) {
        snprintf(s_dbgClaudeParse, sizeof(s_dbgClaudeParse), r.markup ? "markup" : "no-200");
        char e[24]; transportErr(r.code, e, sizeof(e));
        return failSource(s_claudePol, out, r, e, "claude");
    }
    if (!r.parsed) {
        char e[24]; snprintf_P(e, sizeof(e), PSTR("JSON %s"), s_dbgClaudeParse);
        TlsResult p; p.code = 0;
        return failSource(s_claudePol, out, p, e, "claude");
    }
    out = next;
    okSource(s_claudePol, out);
    return true;
}

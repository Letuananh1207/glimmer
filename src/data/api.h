#pragma once
#include <Arduino.h>
#include <ESP8266HTTPClient.h>
#include <functional>
#include <time.h>
#include "storage.h"
#include "usage_types.h"
#include "fetch_policy.h"

namespace Api {
    inline float claudeHeroPct(const Settings& s, const ClaudeData& d) {
        return s.claudeWeeklyHero ? d.weeklyPct : d.sessionPct;
    }

    // Every *Pct field is % REMAINING (history, pace, advice and colours are
    // built on that). The screen shows % USED: convert only when drawing a
    // number or filling a bar. Colour still comes from the remaining value.
    inline float shownPct(float remaining) {
        return remaining < 0 ? remaining : 100.0f - remaining;
    }

    // Data counts as stale once it is older than 3 refresh intervals (with a
    // 15-minute floor so backoff on a 1-minute cadence doesn't flap). Stale
    // data stays on screen, dimmed, with a STALE badge.
    bool isStale(time_t lastOk, const Settings& s);
    // Writes "STALE 14M" into buf when stale, "" otherwise.
    void staleText(time_t lastOk, const Settings& s, char* buf, size_t n);

    // One fetch job each. Update the data passed in and the source's policy
    // state (backoff / auth latch / edge block). Return true on success.
    bool fetchClaude(const Settings& s, ClaudeData& out);

    // Re-derive the credential state (cheap; call after a fetch, on settings
    // change, and periodically so EXPIRING/EXPIRED track the clock). Returns
    // true when a credential itself changed (a new key was pasted).
    bool refreshCred(const Settings& s, ClaudeData& cl);

    const FetchPolicy::State& claudePolicy();

    // Helpers for displaying countdowns.
    String formatCountdown(time_t t);

    struct TlsResult {
        int  code = 0;          // HTTP code, negative = transport error
        bool parsed = false;    // what onBody returned (200 only)
        long retryAfter = -1;   // Retry-After in seconds, -1 when absent
        bool markup = false;    // a 401/403 answered with HTML (edge challenge)
    };

    // Shared TLS GET that streams the body into `onBody` (called only on 200).
    TlsResult tlsGetStream(const char* url,
                           const std::function<void(HTTPClient&)>& addHeaders,
                           const std::function<bool(Stream&)>& onBody);

    // Debug telemetry from the last Claude usage fetch (surfaced in /api/state).
    int  lastClaudeHttp();        // HTTP code (or negative HTTPClient error)
    const char* lastClaudeParse(); // deserialization result ("Ok" on success)

    // TLS heap gate: FetchPolicy::tlsHeapOk (largest block ≥ kTlsMinBlock and
    // free heap ≥ kTlsMinFree). The scheduler refuses to start a TLS job below
    // it (refusals don't count as failures).
}

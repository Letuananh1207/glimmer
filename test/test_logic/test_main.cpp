// Host tests for glimmer's pure logic: usage parsers, fetch policy, time
// parsing, history pace/trend and the night window. Run: pio test -e native
#include <unity.h>
#include <ArduinoJson.h>
#include "usage_parse.h"
#include "fetch_policy.h"
#include "history_core.h"
#include "night_core.h"
#include "timeutil.h"
#include "attention_core.h"
#include "attention_json.h"
#include "utf8.h"
#include "skill_core.h"
#include "projects_core.h"
#include "xp_core.h"
#include "photos_core.h"
#include "control_core.h"
#include "clock_core.h"
#include "desk_wallpaper.h"
#include "clawd_work_core.h"
#include "clawd_work.h"
#include "cursor_core.h"
#include "mines_core.h"
#include "pointer_core.h"
#include "input_core.h"
#include "perf_core.h"
#include "display_core.h"
#include "calc_core.h"
#include "explorer_core.h"
#include "props_core.h"
#include "freecell_core.h"
#include "help_core.h"
#include "netstat_core.h"
#include "help_pages.h"
#include "cpl_core.h"
#include "sol_core.h"
#include "note_core.h"
#include "run_core.h"
#include "search_core.h"
#include "media_core.h"
#include <string>
#include <vector>
#include <time.h>
#include <initializer_list>
#if defined(_WIN32)   // host tests on Windows (MinGW) lack the POSIX localtime_r
static inline struct tm* localtime_r(const time_t* t, struct tm* out) { *out = *localtime(t); return out; }
#endif
#include "clockfmt.h"
#include "qr_payload.h"
#include <qrcode.h>

void setUp() {}
void tearDown() {}

static const time_t T0 = 1790000000;   // 2026-09-21, an arbitrary synced "now"

// Parse a payload through the same filter the device uses.
template <class D, class FilterFn, class ParseFn>
static bool parseFiltered(const char* json, D& out, FilterFn filterFn, ParseFn parseFn) {
    JsonDocument filter; filterFn(filter);
    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, json, DeserializationOption::Filter(filter)));
    return parseFn(doc.template as<JsonVariantConst>(), out);
}

// ── Claude ──────────────────────────────────────────────────────────────────

void test_claude_limits_drive_windows_and_ignore_codenames() {
    const char* json = R"({
      "five_hour": {"utilization": 99, "resets_at": "2026-09-21T10:00:00Z"},
      "seven_day": {"utilization": 99, "resets_at": "2026-09-25T00:00:00Z"},
      "seven_day_opus": {"utilization": 50},
      "nimbus_quill": {"utilization": 0.0},
      "tangelo": null,
      "limits": [
        {"kind": "session",    "percent": 20, "resets_at": "2026-09-21T12:00:00+00:00"},
        {"kind": "weekly_all", "percent": 40, "resets_at": "2026-09-26T00:00:00Z"},
        {"kind": "weekly_scoped", "percent": 30, "scope": {"model": {"display_name": "Fable", "id": null}}},
        {"kind": "weekly_scoped", "percent": 10, "scope": {"model": {"display_name": "Opus"}}}
      ]
    })";
    ClaudeData d;
    TEST_ASSERT_TRUE(parseFiltered(json, d, UsageParse::claudeFilter, UsageParse::claude));
    TEST_ASSERT_EQUAL_FLOAT(80.0f, d.sessionPct);
    TEST_ASSERT_EQUAL_FLOAT(60.0f, d.weeklyPct);
    TEST_ASSERT_EQUAL(TimeUtil::epochUtc(2026, 9, 21, 12, 0, 0), d.sessionReset);
    TEST_ASSERT_EQUAL_STRING("FABLE", d.models[0].label);
    TEST_ASSERT_EQUAL_FLOAT(70.0f, d.models[0].pct);
    TEST_ASSERT_EQUAL_STRING("OPUS", d.models[1].label);
    TEST_ASSERT_EQUAL_FLOAT(90.0f, d.models[1].pct);
    // seven_day_opus is the pre-limits[] spelling → skipped; the codename never appears.
    TEST_ASSERT_EQUAL_FLOAT(-1.0f, d.models[2].pct);
    TEST_ASSERT_EQUAL_STRING("", d.models[2].label);
}

void test_claude_flat_fallback_uses_allowlist_only() {
    const char* json = R"({
      "five_hour": {"utilization": 25, "resets_at": "2026-09-21T10:00:00.000Z"},
      "seven_day": {"utilization": 60},
      "seven_day_opus": {"utilization": 50},
      "nimbus_quill": {"utilization": 0.0},
      "extra_usage": {"utilization": 5}
    })";
    ClaudeData d;
    TEST_ASSERT_TRUE(parseFiltered(json, d, UsageParse::claudeFilter, UsageParse::claude));
    TEST_ASSERT_EQUAL_FLOAT(75.0f, d.sessionPct);
    TEST_ASSERT_EQUAL_FLOAT(40.0f, d.weeklyPct);
    TEST_ASSERT_EQUAL_STRING("OPUS", d.models[0].label);
    TEST_ASSERT_EQUAL_FLOAT(50.0f, d.models[0].pct);
    TEST_ASSERT_EQUAL_STRING("EXTRA", d.models[1].label);
    TEST_ASSERT_EQUAL_FLOAT(95.0f, d.models[1].pct);
    TEST_ASSERT_EQUAL_STRING("", d.models[2].label);
}

void test_claude_unrecognised_shape_is_rejected() {
    ClaudeData d;
    TEST_ASSERT_FALSE(parseFiltered(R"({"type":"error","error":{"message":"nope"}})", d,
                                    UsageParse::claudeFilter, UsageParse::claude));
}

// ── Codex ───────────────────────────────────────────────────────────────────

void test_codex_primary_plus_additional_limit_tag() {
    const char* json = R"({
      "plan_type": "pro",
      "rate_limit": {
        "primary_window": {"used_percent": 35, "reset_at": 1790500000, "limit_window_seconds": 604800},
        "secondary_window": null
      },
      "additional_rate_limits": [
        {"limit_name": "codex-spark", "rate_limit": {"primary_window": {"used_percent": 10, "reset_at": 1790100000, "limit_window_seconds": 18000}}}
      ],
      "credits": {"has_credits": true, "balance": "12.50"}
    })";
    CodexData d;
    TEST_ASSERT_TRUE(parseFiltered(json, d, UsageParse::codexFilter, UsageParse::codex));
    TEST_ASSERT_EQUAL_FLOAT(65.0f, d.primaryPct);
    TEST_ASSERT_EQUAL(604800, d.primaryWinSec);
    TEST_ASSERT_EQUAL_FLOAT(90.0f, d.secondaryPct);
    TEST_ASSERT_EQUAL_STRING("SPARK", d.secondaryTag);
    TEST_ASSERT_EQUAL_FLOAT(12.5f, d.creditsRemain);
}

void test_codex_missing_primary_is_rejected() {
    CodexData d;
    TEST_ASSERT_FALSE(parseFiltered(R"({"rate_limit":{}})", d, UsageParse::codexFilter, UsageParse::codex));
}

// ── Time ────────────────────────────────────────────────────────────────────

void test_iso8601_variants() {
    time_t base = TimeUtil::epochUtc(2026, 9, 21, 10, 0, 0);
    TEST_ASSERT_EQUAL(base, TimeUtil::parseIso8601("2026-09-21T10:00:00Z"));
    TEST_ASSERT_EQUAL(base, TimeUtil::parseIso8601("2026-09-21T10:00:00.123456+00:00"));
    TEST_ASSERT_EQUAL(base, TimeUtil::parseIso8601("2026-09-21T15:30:00+05:30"));
    TEST_ASSERT_EQUAL(0, TimeUtil::parseIso8601("garbage"));
    TEST_ASSERT_EQUAL(0, TimeUtil::epochUtc(1970, 1, 1, 0, 0, 0));
}

// ── Fetch policy ────────────────────────────────────────────────────────────

void test_backoff_steps_and_cap() {
    FetchPolicy::State st;
    uint32_t expect[] = {60, 120, 240, 300, 300};
    for (uint32_t e : expect) { FetchPolicy::onFailure(st, -1, -1); TEST_ASSERT_EQUAL_UINT32(e, st.waitS); }
    FetchPolicy::onSuccess(st, T0);
    TEST_ASSERT_EQUAL(0, st.fails);
    TEST_ASSERT_EQUAL_UINT32(0, st.waitS);
    TEST_ASSERT_EQUAL(T0, st.lastOk);
}

void test_auth_latch_needs_two_consecutive() {
    FetchPolicy::State st;
    FetchPolicy::onFailure(st, 403, -1);
    TEST_ASSERT_FALSE(st.authLatched);
    FetchPolicy::onFailure(st, 500, -1);          // a non-auth error breaks the streak
    FetchPolicy::onFailure(st, 401, -1);
    TEST_ASSERT_FALSE(st.authLatched);
    FetchPolicy::onFailure(st, 401, -1);
    TEST_ASSERT_TRUE(st.authLatched);
    TEST_ASSERT_TRUE(FetchPolicy::shouldSurface(st));
    FetchPolicy::onSuccess(st, T0);
    TEST_ASSERT_FALSE(st.authLatched);
}

void test_silent_failures_before_surfacing() {
    FetchPolicy::State st;
    FetchPolicy::onFailure(st, -1, -1);
    FetchPolicy::onFailure(st, -1, -1);
    TEST_ASSERT_FALSE(FetchPolicy::shouldSurface(st));
    FetchPolicy::onFailure(st, -1, -1);
    TEST_ASSERT_TRUE(FetchPolicy::shouldSurface(st));
}

void test_retry_after_seconds_date_and_cap() {
    TEST_ASSERT_EQUAL(-1, FetchPolicy::retryAfterSec("", T0));
    TEST_ASSERT_EQUAL(120, FetchPolicy::retryAfterSec("120", T0));
    TEST_ASSERT_EQUAL(6 * 3600, FetchPolicy::retryAfterSec("999999", T0));
    time_t at = TimeUtil::parseHttpDate("Wed, 21 Oct 2015 07:28:00 GMT");
    TEST_ASSERT_EQUAL(TimeUtil::epochUtc(2015, 10, 21, 7, 28, 0), at);
    TEST_ASSERT_EQUAL(600, FetchPolicy::retryAfterSec("Wed, 21 Oct 2015 07:28:00 GMT", at - 600));
    TEST_ASSERT_EQUAL(-1, FetchPolicy::retryAfterSec("Someday", T0));

    FetchPolicy::State st;                          // Retry-After beats a shorter backoff step
    FetchPolicy::onFailure(st, 429, 900);
    TEST_ASSERT_EQUAL_UINT32(900, st.waitS);
}

// ── History ─────────────────────────────────────────────────────────────────

static History::Ring ring;

void test_history_slot_tag_rejects_previous_lap() {
    History::clear(ring);
    History::record(ring, T0, History::CODEX_WEEK, 80);
    uint32_t h = (uint32_t)(T0 / 3600);
    TEST_ASSERT_EQUAL_INT8(80, History::at(ring, h, History::CODEX_WEEK));
    TEST_ASSERT_EQUAL_INT8(-1, History::at(ring, h + History::kSlots, History::CODEX_WEEK));
    TEST_ASSERT_EQUAL_INT8(-1, History::at(ring, h, History::CLAUDE_WEEK));
}

void test_history_last_reading() {
    History::clear(ring);
    TEST_ASSERT_EQUAL(0, History::lastReading(ring, History::CODEX_WEEK, T0));
    History::record(ring, T0 - 30 * 3600, History::CODEX_WEEK, 40);
    History::record(ring, T0 - 5 * 3600,  History::CODEX_WEEK, 30);
    TEST_ASSERT_EQUAL((T0 / 3600 - 5) * 3600, History::lastReading(ring, History::CODEX_WEEK, T0));
    TEST_ASSERT_EQUAL(0, History::lastReading(ring, History::CLAUDE_WEEK, T0));
}

void test_pace_empty_before_reset() {
    History::clear(ring);
    // 10 points per hour over the last 4 hours: 90 → 50.
    for (int i = 4; i >= 1; i--) History::record(ring, T0 - i * 3600, History::CLAUDE_WEEK, 50 + i * 10);
    History::Pace p = History::pace(ring, History::CLAUDE_WEEK, 50, T0, T0 + 24 * 3600);
    TEST_ASSERT_EQUAL(History::Pace::EMPTY, p.kind);
    TEST_ASSERT_INT_WITHIN(60, 5 * 3600, p.sec);     // 50 left at 10/h ≈ 5 h
    char buf[40]; History::paceText(p, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("HẾT SAU 5G", buf);
}

void test_pace_lasts_until_reset() {
    History::clear(ring);
    for (int i = 4; i >= 1; i--) History::record(ring, T0 - i * 3600, History::CLAUDE_WEEK, 80 + i);
    History::Pace p = History::pace(ring, History::CLAUDE_WEEK, 80, T0, T0 + 10 * 3600);
    TEST_ASSERT_EQUAL(History::Pace::AT_RESET, p.kind);
    TEST_ASSERT_EQUAL(70, p.pct);                    // 1 point/h for 10 h
    char buf[40]; History::paceText(p, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("~70% KHI ĐẶT LẠI", buf);
}

void test_pace_stops_at_window_reset_and_needs_span() {
    History::clear(ring);
    History::record(ring, T0 - 5 * 3600, History::CODEX_WEEK, 5);    // previous window
    History::record(ring, T0 - 1 * 3600, History::CODEX_WEEK, 100);  // after the reset
    History::Pace p = History::pace(ring, History::CODEX_WEEK, 98, T0, T0 + 3 * 86400);
    TEST_ASSERT_EQUAL(History::Pace::NONE, p.kind);  // only 1 h in this window
}

void test_trend_sums_drops_and_skips_resets() {
    History::clear(ring);
    // Today (UTC): 100 → 90 → 95 (reset, ignored) → 80 = 10 + 15 = 25 used.
    time_t day0 = (T0 / 86400) * 86400;              // today's UTC midnight
    time_t now  = day0 + 12 * 3600;
    History::record(ring, day0 + 1 * 3600, History::CLAUDE_WEEK, 100);
    History::record(ring, day0 + 2 * 3600, History::CLAUDE_WEEK, 90);
    History::record(ring, day0 + 3 * 3600, History::CLAUDE_WEEK, 95);
    History::record(ring, day0 + 4 * 3600, History::CLAUDE_WEEK, 80);
    // Yesterday: 60 → 20 = 40 used (the heaviest day).
    History::record(ring, day0 - 20 * 3600, History::CLAUDE_WEEK, 60);
    History::record(ring, day0 - 10 * 3600, History::CLAUDE_WEEK, 20);
    History::Trend t = History::trend(ring, History::CLAUDE_WEEK, now, 0);
    TEST_ASSERT_TRUE(t.have[6]);
    TEST_ASSERT_EQUAL_FLOAT(25.0f, t.burn[6]);
    TEST_ASSERT_EQUAL_FLOAT(40.0f, t.burn[5]);
    TEST_ASSERT_EQUAL(5, t.heaviest);
    TEST_ASSERT_FALSE(t.have[0]);
}

// ── Credential state ────────────────────────────────────────────────────────

void test_markup_403_blocks_but_never_latches_auth() {
    FetchPolicy::State st;
    FetchPolicy::onFailure(st, 403, -1, true);
    FetchPolicy::onFailure(st, 403, -1, true);
    FetchPolicy::onFailure(st, 403, -1, true);
    TEST_ASSERT_FALSE(st.authLatched);
    TEST_ASSERT_TRUE(FetchPolicy::blocked(st));
    TEST_ASSERT_TRUE(st.waitS >= FetchPolicy::kBlockedWaitS);
    TEST_ASSERT_EQUAL(Cred::BLOCKED, CredState::derive(true, st, 0, T0, true));
    // A JSON 403 after the challenges starts the auth count from scratch.
    FetchPolicy::onFailure(st, 403, -1, false);
    TEST_ASSERT_FALSE(FetchPolicy::blocked(st));
    TEST_ASSERT_FALSE(st.authLatched);
}

void test_jwt_exp_decode() {
    TEST_ASSERT_EQUAL(1790000000,
        CredState::jwtExp("eyJhbGciOiJub25lIn0.eyJzdWIiOiJ1LTEiLCJleHAiOjE3OTAwMDAwMDAsImlhdCI6MTc4OTAwMDAwMH0.sig"));
    TEST_ASSERT_EQUAL(1790003600,
        CredState::jwtExp("eyJhbGciOiJub25lIn0.eyJodHRwczovL2FwaS5vcGVuYWkuY29tL2F1dGgiOnsieCI6MX0sImV4cCI6MTc5MDAwMzYwMH0.s"));
    // Regression: real access tokens carry 1-2 KB of claims with `exp` near
    // the end, after an "expires_in" decoy. A bounded buffer missed it.
    static const char kLong[] =
    "eyJhbGciOiJSUzI1NiJ9.eyJodHRwczovL2FwaS5vcGVuYWkuY29tL3Byb2ZpbGUiOnsiZW1haWwiOiJ4eHh4eHh4e"
    "Hh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh"
    "4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4e"
    "Hh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh"
    "4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4e"
    "Hh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh"
    "4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4eHh4In0sInNjcCI6WyJhY"
    "WFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWF"
    "hYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhY"
    "WFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWF"
    "hYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhY"
    "WFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWEiLCJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJ"
    "iYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiY"
    "mJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJ"
    "iYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiY"
    "mJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmIiXSwiZXh"
    "waXJlc19pbiI6OTk5LCJleHAiOjE3NTQyNTE4Njl9.sig";
    TEST_ASSERT_TRUE(strlen(kLong) > 1400);
    TEST_ASSERT_EQUAL(1754251869, CredState::jwtExp(kLong));
    TEST_ASSERT_EQUAL(0, CredState::jwtExp("sk-ant-sid02-not-a-jwt"));
    TEST_ASSERT_EQUAL(0, CredState::jwtExp("a.b"));
    TEST_ASSERT_EQUAL(0, CredState::jwtExp(""));
}

void test_cred_derivation_order() {
    FetchPolicy::State ok;
    TEST_ASSERT_EQUAL(Cred::NOT_SET,  CredState::derive(false, ok, 0, T0, false));
    TEST_ASSERT_EQUAL(Cred::CHECKING, CredState::derive(true,  ok, 0, T0, false));
    TEST_ASSERT_EQUAL(Cred::OK,       CredState::derive(true,  ok, 0, T0, true));
    TEST_ASSERT_EQUAL(Cred::EXPIRING, CredState::derive(true,  ok, T0 + 3600, T0, true));
    TEST_ASSERT_EQUAL(Cred::OK,       CredState::derive(true,  ok, T0 + 30L * 86400L, T0, true));
    TEST_ASSERT_EQUAL(Cred::EXPIRED,  CredState::derive(true,  ok, T0 - 1, T0, true));
    FetchPolicy::State rej;
    FetchPolicy::onFailure(rej, 401, -1);
    FetchPolicy::onFailure(rej, 401, -1);
    TEST_ASSERT_EQUAL(Cred::REJECTED, CredState::derive(true, rej, 0, T0, true));
    // Our own clock's verdict (expired JWT) outranks upstream's.
    TEST_ASSERT_EQUAL(Cred::EXPIRED,  CredState::derive(true, rej, T0 - 1, T0, true));
    TEST_ASSERT_TRUE(CredState::bad(Cred::BLOCKED));
    TEST_ASSERT_FALSE(CredState::bad(Cred::EXPIRING));
}

void test_cred_meta_labels() {
    char b[24];
    CredState::meta(Cred::EXPIRING, T0 + 2 * 86400L + 60, T0, b, sizeof(b));
    TEST_ASSERT_EQUAL_STRING("HẠN 2NG", b);
    CredState::meta(Cred::REJECTED, 0, T0, b, sizeof(b));
    TEST_ASSERT_EQUAL_STRING("KHÓA LỖI", b);
    CredState::meta(Cred::OK, 0, T0, b, sizeof(b));
    TEST_ASSERT_EQUAL_STRING("", b);
}

void test_notice_rate_limit() {
    CredState::NoticeLog log;
    TEST_ASSERT_TRUE(CredState::noticeDue(log, CredState::NOTICE_BAD, T0));
    log.last[CredState::NOTICE_BAD] = T0;
    TEST_ASSERT_FALSE(CredState::noticeDue(log, CredState::NOTICE_BAD, T0 + 11 * 3600));
    TEST_ASSERT_TRUE (CredState::noticeDue(log, CredState::NOTICE_BAD, T0 + 12 * 3600));
    TEST_ASSERT_TRUE (CredState::noticeDue(log, CredState::NOTICE_EXPIRING, T0));
}

// ── Reset credits ───────────────────────────────────────────────────────────

void test_claude_grants_found_under_any_key() {
    const char* json = R"({
      "five_hour": {"utilization": 10},
      "seven_day": {"utilization": 20},
      "cedar_thing": {"grants": [
        {"resets_left": 1, "ends_at": "2026-10-20T00:00:00Z", "usable_now": false, "clears": ["seven_day"]},
        {"resets_left": 2, "ends_at": "2026-10-25T00:00:00Z", "usable_now": true,  "clears": ["five_hour", "seven_day"]}
      ]},
      "other": {"utilization": 5}
    })";
    ClaudeData d;
    TEST_ASSERT_TRUE(parseFiltered(json, d, UsageParse::claudeFilter, UsageParse::claude));
    TEST_ASSERT_EQUAL_UINT8(2, d.resets.left);          // usable beats sooner-but-locked
    TEST_ASSERT_TRUE(d.resets.usable);
    TEST_ASSERT_EQUAL(TimeUtil::epochUtc(2026, 10, 25, 0, 0, 0), d.resets.endsAt);
    TEST_ASSERT_EQUAL_STRING("session + weekly", d.resets.title);
}

void test_claude_without_grants_has_no_resets() {
    ClaudeData d;
    TEST_ASSERT_TRUE(parseFiltered(R"({"five_hour":{"utilization":1},"x":{"grants":[]}})", d,
                                   UsageParse::claudeFilter, UsageParse::claude));
    TEST_ASSERT_EQUAL_UINT8(0, d.resets.left);
}

void test_codex_reset_credits() {
    const char* json = R"({"available_count": 2, "credits": [
        {"status": "used",      "expires_at": "2026-10-09T00:00:00Z", "title": "old"},
        {"status": "available", "expires_at": "2026-10-30T00:00:00Z", "title": "later"},
        {"status": "available", "expires_at": "2026-10-12T00:00:00Z", "title": "Weekly reset"}
    ]})";
    ResetGrant g;
    TEST_ASSERT_TRUE(parseFiltered(json, g, UsageParse::codexResetsFilter, UsageParse::codexResets));
    TEST_ASSERT_EQUAL_UINT8(2, g.left);
    TEST_ASSERT_EQUAL(TimeUtil::epochUtc(2026, 10, 12, 0, 0, 0), g.endsAt);
    TEST_ASSERT_EQUAL_STRING("Weekly reset", g.title);

    TEST_ASSERT_TRUE(parseFiltered(R"({"available_count": 0, "credits": []})", g,
                                   UsageParse::codexResetsFilter, UsageParse::codexResets));
    TEST_ASSERT_EQUAL_UINT8(0, g.left);
}

// ── Attention queue ─────────────────────────────────────────────────────────

static Attention::Item mk(const char* id, Attention::Kind k, uint32_t expires = 0) {
    Attention::Item it;
    snprintf(it.id, sizeof(it.id), "%s", id);
    it.kind = k;
    it.expires = expires;
    return it;
}

void test_attention_upsert_updates_in_place() {
    Attention::Queue q;
    bool fresh = false;
    Attention::Item a = mk("build", Attention::K_PROGRESS);
    a.progress = 10;
    TEST_ASSERT_TRUE(Attention::upsert(q, a, 100, &fresh) >= 0);
    TEST_ASSERT_TRUE(fresh);
    a.progress = 60;
    Attention::upsert(q, a, 200, &fresh);
    TEST_ASSERT_FALSE(fresh);                                 // same id → no new interruption
    TEST_ASSERT_EQUAL(1, Attention::count(q));
    int i = Attention::find(q, "build");
    TEST_ASSERT_EQUAL_INT8(60, q.items[i].progress);
    TEST_ASSERT_EQUAL_UINT32(100, q.items[i].created);       // age kept across updates
    // Escalation (progress → error) counts as fresh and restarts the age.
    Attention::upsert(q, mk("build", Attention::K_ERROR), 300, &fresh);
    TEST_ASSERT_TRUE(fresh);
    TEST_ASSERT_EQUAL_UINT32(300, q.items[i].created);
}

void test_attention_order_and_eviction() {
    Attention::Queue q;
    Attention::upsert(q, mk("i1", Attention::K_INFO), 1);
    Attention::upsert(q, mk("a1", Attention::K_APPROVAL), 2);
    Attention::upsert(q, mk("s1", Attention::K_SUCCESS), 3);
    Attention::upsert(q, mk("a0", Attention::K_APPROVAL), 4);
    Attention::upsert(q, mk("e1", Attention::K_ERROR), 5);
    int ord[Attention::kMax];
    TEST_ASSERT_EQUAL(5, Attention::ordered(q, ord));
    TEST_ASSERT_EQUAL_STRING("a1", q.items[ord[0]].id);       // oldest approval first
    TEST_ASSERT_EQUAL_STRING("a0", q.items[ord[1]].id);
    TEST_ASSERT_EQUAL_STRING("e1", q.items[ord[2]].id);
    TEST_ASSERT_EQUAL_STRING("i1", q.items[ord[4]].id);
    // Full: a warning evicts the info card.
    TEST_ASSERT_TRUE(Attention::upsert(q, mk("w1", Attention::K_WARNING), 6) >= 0);
    TEST_ASSERT_EQUAL(-1, Attention::find(q, "i1"));
    // Fill with approvals; an info card can then not get in.
    Attention::Queue full;
    for (int k = 0; k < Attention::kMax; k++) {
        char id[8]; snprintf(id, sizeof(id), "a%d", k);
        Attention::upsert(full, mk(id, Attention::K_APPROVAL), 10 + k);
    }
    TEST_ASSERT_EQUAL(-1, Attention::upsert(full, mk("x", Attention::K_ERROR), 20));
    TEST_ASSERT_EQUAL(Attention::kMax, Attention::countWaiting(full, 100));
}

void test_attention_expire_and_clear() {
    Attention::Queue q;
    Attention::upsert(q, mk("t", Attention::K_INFO, 50), 10);
    Attention::upsert(q, mk("forever", Attention::K_INFO, 0), 10);
    TEST_ASSERT_EQUAL(0, Attention::expire(q, 49));
    TEST_ASSERT_EQUAL(1, Attention::expire(q, 50));
    TEST_ASSERT_TRUE(Attention::clear(q, "forever"));
    TEST_ASSERT_FALSE(Attention::clear(q, "forever"));
    TEST_ASSERT_EQUAL(0, Attention::count(q));
}

void test_attention_holds_screen() {
    Attention::Item it = mk("x", Attention::K_INFO);
    it.used = true; it.interruptUntil = 130;
    TEST_ASSERT_TRUE(Attention::holdsScreen(it, 100, true));
    TEST_ASSERT_FALSE(Attention::holdsScreen(it, 130, true));
    it.display = Attention::SHOW_QUEUE;
    TEST_ASSERT_FALSE(Attention::holdsScreen(it, 100, true));  // queued: listed only
    Attention::Item ap = mk("y", Attention::K_APPROVAL);
    ap.used = true; ap.interruptUntil = 0;
    TEST_ASSERT_TRUE(Attention::holdsScreen(ap, 999, true));   // pinned until answered
    TEST_ASSERT_FALSE(Attention::holdsScreen(ap, 999, false));
}

void test_attention_hook_mapping() {
    Attention::Item it;
    Attention::HookEvent e;
    e.event = "Notification"; e.type = "permission_prompt";
    e.session = "abcdef0123456789"; e.cwd = "/Users/me/src/glimmer/";
    e.message = "Claude needs your permission to use Bash";
    TEST_ASSERT_EQUAL(Attention::HOOK_UPSERT,
        Attention::fromHook(Attention::AGENT_CLAUDE, e, false, 1800, 1000, it));
    TEST_ASSERT_EQUAL(Attention::K_APPROVAL, it.kind);
    TEST_ASSERT_EQUAL_STRING("claude:abcdef01", it.id);
    TEST_ASSERT_EQUAL_STRING("glimmer", it.project);
    TEST_ASSERT_EQUAL_STRING("wants to use Bash", it.body);
    TEST_ASSERT_EQUAL_UINT32(2800, it.expires);

    // Codex PermissionRequest with the command as detail.
    Attention::HookEvent c;
    c.event = "PermissionRequest"; c.session = "s1"; c.tool = "Bash"; c.detail = "pio run";
    Attention::fromHook(Attention::AGENT_CODEX, c, false, 1800, 1000, it);
    TEST_ASSERT_EQUAL(Attention::K_APPROVAL, it.kind);
    TEST_ASSERT_EQUAL_STRING("codex:s1", it.id);
    TEST_ASSERT_EQUAL_STRING("Bash: pio run", it.body);

    Attention::HookEvent idle; idle.event = "Notification"; idle.type = "idle_prompt"; idle.session = "s1";
    Attention::fromHook(Attention::AGENT_CLAUDE, idle, false, 1800, 1000, it);
    TEST_ASSERT_EQUAL(Attention::K_INPUT, it.kind);

    const char* clears[] = {"PostToolUse", "PostToolUseFailure", "UserPromptSubmit", "SessionEnd", "Stop"};
    for (const char* ev : clears) {
        Attention::HookEvent x; x.event = ev; x.session = "s1";
        TEST_ASSERT_EQUAL(Attention::HOOK_CLEAR,
            Attention::fromHook(Attention::AGENT_CLAUDE, x, false, 1800, 1000, it));
        TEST_ASSERT_EQUAL_STRING("claude:s1", it.id);
    }
    // Stop with done cards on → a short success card replacing the session's card.
    Attention::HookEvent stop; stop.event = "Stop"; stop.session = "s1";
    TEST_ASSERT_EQUAL(Attention::HOOK_UPSERT,
        Attention::fromHook(Attention::AGENT_CLAUDE, stop, true, 1800, 1000, it));
    TEST_ASSERT_EQUAL(Attention::K_SUCCESS, it.kind);
    TEST_ASSERT_EQUAL_UINT32(1020, it.expires);
    // Unrelated events do nothing.
    Attention::HookEvent pre; pre.event = "PreToolUse";
    TEST_ASSERT_EQUAL(Attention::HOOK_NONE,
        Attention::fromHook(Attention::AGENT_CLAUDE, pre, true, 1800, 1000, it));
}

void test_codex_stop_is_a_delayed_your_turn() {
    Attention::Item it, extra;
    Attention::HookEvent stop;
    stop.event = "Stop"; stop.session = "abcd1234-x"; stop.cwd = "/w/api";
    stop.message = "Which database should the migration target?";
    TEST_ASSERT_EQUAL(Attention::HOOK_UPSERT,
        Attention::fromHook(Attention::AGENT_CODEX, stop, false, 1800, 1000, it, &extra));
    TEST_ASSERT_EQUAL(Attention::K_INPUT, it.kind);
    TEST_ASSERT_EQUAL_STRING("codex:abcd1234", it.id);
    TEST_ASSERT_EQUAL_UINT32(1000 + Attention::kCodexIdleS, it.showAfter);
    TEST_ASSERT_FALSE(extra.used);                            // done cards off

    // Hidden for the first minute: not listed, not holding, not counted.
    Attention::Queue q;
    Attention::upsert(q, it, 1000);
    int ord[Attention::kMax];
    TEST_ASSERT_EQUAL(0, Attention::ordered(q, ord, 1030));
    TEST_ASSERT_EQUAL(0, Attention::countWaiting(q, 1030));
    TEST_ASSERT_FALSE(Attention::holdsScreen(q.items[0], 1030, true));
    TEST_ASSERT_EQUAL(1, Attention::ordered(q, ord, 1060));
    TEST_ASSERT_EQUAL(1, Attention::countWaiting(q, 1060));
    TEST_ASSERT_TRUE(Attention::holdsScreen(q.items[0], 1060, true));
    TEST_ASSERT_EQUAL(1, Attention::ordered(q, ord));       // unfiltered list still has it

    // A reply before then clears it — nothing ever shows.
    Attention::HookEvent reply; reply.event = "UserPromptSubmit"; reply.session = "abcd1234-x";
    Attention::Item c;
    TEST_ASSERT_EQUAL(Attention::HOOK_CLEAR,
        Attention::fromHook(Attention::AGENT_CODEX, reply, false, 1800, 1010, c));
    TEST_ASSERT_TRUE(Attention::clear(q, c.id));

    // Done cards on: a DONE card now, next to the delayed your-turn card.
    Attention::fromHook(Attention::AGENT_CODEX, stop, true, 1800, 1000, it, &extra);
    TEST_ASSERT_TRUE(extra.used);
    TEST_ASSERT_EQUAL(Attention::K_SUCCESS, extra.kind);
    TEST_ASSERT_EQUAL_STRING("codex:abcd1234:done", extra.id);
    TEST_ASSERT_EQUAL_UINT32(0, extra.showAfter);
    TEST_ASSERT_EQUAL(Attention::K_INPUT, it.kind);
}

void test_attention_json_legacy_and_new() {
    JsonDocument d;
    // Legacy /push body: colour → kind, duration holds the screen throughout.
    deserializeJson(d, R"({"title":"Build #2310","value":"passed","subtitle":"main","color":"mint","duration_s":45})");
    Attention::Item it;
    Attention::fromJson(d.as<JsonVariantConst>(), 1000, 1800, 7, it);
    TEST_ASSERT_EQUAL(Attention::K_SUCCESS, it.kind);
    TEST_ASSERT_EQUAL_STRING("push:7", it.id);
    TEST_ASSERT_EQUAL_STRING("passed", it.value);
    TEST_ASSERT_EQUAL_STRING("main", it.body);
    TEST_ASSERT_EQUAL_UINT32(1045, it.expires);
    TEST_ASSERT_EQUAL_UINT32(1045, it.interruptUntil);

    deserializeJson(d, R"({"id":"tests","kind":"progress","title":"TESTS","progress":64,"agent":"codex"})");
    Attention::fromJson(d.as<JsonVariantConst>(), 1000, 1800, 8, it);
    TEST_ASSERT_EQUAL_STRING("tests", it.id);
    TEST_ASSERT_EQUAL(Attention::SHOW_QUEUE, it.display);     // progress defaults to queue
    TEST_ASSERT_EQUAL_STRING("64%", it.value);
    TEST_ASSERT_EQUAL(Attention::AGENT_CODEX, it.agent);
    TEST_ASSERT_EQUAL_UINT32(1000 + 3600, it.expires);

    deserializeJson(d, R"({"title":"BLOCKED","kind":"approval","ttl_s":0})");
    Attention::fromJson(d.as<JsonVariantConst>(), 1000, 1800, 9, it);
    TEST_ASSERT_EQUAL_UINT32(0, it.expires);                  // until cleared
    TEST_ASSERT_EQUAL_UINT32(1000 + Attention::kInterruptS, it.interruptUntil);
}

// ── Night ───────────────────────────────────────────────────────────────────

void test_night_window_wraps_and_disables() {
    TEST_ASSERT_TRUE (Night::inWindow(23 * 60, 22 * 60 + 30, 7 * 60));
    TEST_ASSERT_TRUE (Night::inWindow(6 * 60 + 59, 22 * 60 + 30, 7 * 60));
    TEST_ASSERT_FALSE(Night::inWindow(7 * 60, 22 * 60 + 30, 7 * 60));
    TEST_ASSERT_FALSE(Night::inWindow(22 * 60, 22 * 60 + 30, 7 * 60));
    TEST_ASSERT_TRUE (Night::inWindow(13 * 60, 12 * 60, 14 * 60));
    TEST_ASSERT_FALSE(Night::inWindow(13 * 60, 600, 600));
}

void test_night_brightness() {
    TEST_ASSERT_EQUAL(80, Night::brightness(Night::DIM,  false, false, 80, 15));
    TEST_ASSERT_EQUAL(15, Night::brightness(Night::DIM,  true,  false, 80, 15));
    TEST_ASSERT_EQUAL(80, Night::brightness(Night::NONE, true,  false, 80, 15));
    TEST_ASSERT_EQUAL(0,  Night::brightness(Night::DARK, true,  false, 80, 15));
    TEST_ASSERT_EQUAL(15, Night::brightness(Night::DARK, true,  true,  80, 15));
}

// ── UTF-8 (Vietnamese UI) ──────────────────────────────────────────────────

void test_utf8_never_splits_a_letter() {
    char b[6];
    Utf8::copy(b, sizeof(b), "ĐANG CHỜ");          // Đ=2 bytes: "ĐANG" fits, " CHỜ" not
    TEST_ASSERT_EQUAL_STRING("ĐANG", b);
    char c[4];
    Utf8::copy(c, sizeof(c), "aỜ");                  // Ờ is 3 bytes: only "a" fits
    TEST_ASSERT_EQUAL_STRING("a", c);
    const char* s = "lỗi";
    TEST_ASSERT_EQUAL(1, (int)Utf8::prevChar(s, 4)); // step back over ỗ to its lead byte
    Attention::Item it;                               // the queue truncates the same way
    Attention::copyStr(it.value, sizeof(it.value), "TOKEN CODEX BỊ TỪ ỒN");    // 26 B into 24
    TEST_ASSERT_EQUAL_STRING("TOKEN CODEX BỊ TỪ ", it.value);         // byte 23 is inside Ồ
}

void test_utf8_case_mapping_vietnamese() {
    char a[] = "đang chờ bạn · ưu tiên ỹ";
    Utf8::upper(a);
    TEST_ASSERT_EQUAL_STRING("ĐANG CHỜ BẠN · ƯU TIÊN Ỹ", a);
    char b[] = "ĐÃ XONG ĂN ƠN";
    Utf8::sentence(b);
    TEST_ASSERT_EQUAL_STRING("Đã xong ăn ơn", b);
}

void test_short_duration_units() {
    char d[8];
    TimeUtil::shortDuration(45 * 60, d, sizeof(d));      TEST_ASSERT_EQUAL_STRING("45P", d);
    TimeUtil::shortDuration(6 * 3600, d, sizeof(d));     TEST_ASSERT_EQUAL_STRING("6G", d);
    TimeUtil::shortDuration(3 * 86400, d, sizeof(d));    TEST_ASSERT_EQUAL_STRING("3NG", d);
    TimeUtil::shortDuration(999L * 86400, d, sizeof(d)); TEST_ASSERT_EQUAL_STRING("999NG", d);
}

// Design P-2026-11-25.4 token text.duration.countdown.
void test_countdown_units() {
    char b[12];
    TimeUtil::countdown(0, b, sizeof(b));                    TEST_ASSERT_EQUAL_STRING("ngay", b);
    TimeUtil::countdown(-5, b, sizeof(b));                   TEST_ASSERT_EQUAL_STRING("ngay", b);
    TimeUtil::countdown(14 * 60 + 30, b, sizeof(b));         TEST_ASSERT_EQUAL_STRING("14P", b);
    TimeUtil::countdown(2 * 3600 + 14 * 60, b, sizeof(b));   TEST_ASSERT_EQUAL_STRING("2G 14P", b);
    TimeUtil::countdown(18 * 3600 + 5 * 60, b, sizeof(b));   TEST_ASSERT_EQUAL_STRING("18G 5P", b);
    TimeUtil::countdown(4 * 86400, b, sizeof(b));            TEST_ASSERT_EQUAL_STRING("4NG", b);
    TimeUtil::countdown(23L * 3600 + 59 * 60, b, sizeof(b)); TEST_ASSERT_EQUAL_STRING("23G 59P", b);
}

void test_taskbar_buttons_and_badge() {
    using namespace XPCore;
    TEST_ASSERT_EQUAL(BTN_NO_BAR, buttonFor("Night"));
    TEST_ASSERT_EQUAL(BTN_NO_BAR, buttonFor(nullptr));
    TEST_ASSERT_EQUAL(BTN_CLAUDE, buttonFor("Attention"));   // agent cards are Claude windows
    TEST_ASSERT_EQUAL(BTN_NONE, buttonFor("Info"));
    TEST_ASSERT_EQUAL(BTN_NONE, buttonFor("Home"));          // the desktop: no button pressed
    TEST_ASSERT_EQUAL(BTN_WEATHER, buttonFor("Weather"));
    TEST_ASSERT_EQUAL(BTN_WEATHER, buttonFor("Forecast"));
    TEST_ASSERT_EQUAL(BTN_CLOCK, buttonFor("Clock"));
    const char* agent[] = {"Agents", "Claude", "Codex", "AI", "Trend", "Setup"};
    for (const char* n : agent) {
        TEST_ASSERT_EQUAL(BTN_CLAUDE, buttonFor(n));
        TEST_ASSERT_EQUAL(ICON_CLAWD, iconFor(n));
    }
    TEST_ASSERT_EQUAL(ICON_INFO, iconFor("Info"));
    TEST_ASSERT_EQUAL(ICON_WEATHER, iconFor("Forecast"));
    TEST_ASSERT_EQUAL(ICON_NONE, iconFor("Night"));
    TEST_ASSERT_EQUAL(-1, badgeGlyph(0));
    TEST_ASSERT_EQUAL(1, badgeGlyph(1));
    TEST_ASSERT_EQUAL(9, badgeGlyph(9));
    TEST_ASSERT_EQUAL(10, badgeGlyph(10));   // '+'
    // Orange Claude button: approval / question / error cards only.
    TEST_ASSERT_TRUE(flashes(Attention::K_APPROVAL));
    TEST_ASSERT_TRUE(flashes(Attention::K_INPUT));
    TEST_ASSERT_TRUE(flashes(Attention::K_ERROR));
    TEST_ASSERT_FALSE(flashes(Attention::K_PROGRESS));
    TEST_ASSERT_FALSE(flashes(Attention::K_SUCCESS));
}

// P-2026-11-26.14: one button per open window (the last 4), the top one
// pressed while it shows; badge / orange on the Claude window's button.
void test_taskbar_state_looks() {
    using namespace XPCore;
    BarState s;
    const int8_t open[] = {PROG_CLAUDE, PROG_WEATHER};
    fillBar(s, open, 2, PROG_WEATHER, PROG_WEATHER);
    s.badge = 1;
    TEST_ASSERT_EQUAL(PROG_CLAUDE, s.prog[0]);
    TEST_ASSERT_EQUAL(PROG_WEATHER, s.prog[1]);
    TEST_ASSERT_EQUAL(PROG_NONE, s.prog[2]);
    TEST_ASSERT_EQUAL(1, s.pressed);
    TEST_ASSERT_EQUAL(LOOK_NORMAL, lookOfSlot(0, s));
    TEST_ASSERT_EQUAL(LOOK_PRESSED, lookOfSlot(1, s));
    TEST_ASSERT_EQUAL(1, badgeOnSlot(0, s));      // on Claude, pressed or not
    TEST_ASSERT_EQUAL(-1, badgeOnSlot(1, s));
    // The desktop shows: nothing pressed; the top window stays a raised button.
    BarState d;
    fillBar(d, open, 2, PROG_WEATHER, PROG_NONE);
    TEST_ASSERT_EQUAL(-1, d.pressed);
    TEST_ASSERT_TRUE(slotChanged(1, s, d));
    TEST_ASSERT_FALSE(slotChanged(2, s, d));
    // A card that needs you: the Claude button orange, no badge (XP-Attention).
    BarState f = s; f.flash = true;
    TEST_ASSERT_EQUAL(LOOK_FLASH, lookOfSlot(0, f));
    TEST_ASSERT_EQUAL(-1, badgeOnSlot(0, f));
    TEST_ASSERT_TRUE(slotChanged(0, s, f));
    TEST_ASSERT_FALSE(slotChanged(1, s, f));
    // More than 4 open: the last 4 in opening order.
    const int8_t many[] = {PROG_CLAUDE, PROG_CODEX, PROG_WEATHER, PROG_CLOCK, PROG_INFO};
    BarState m;
    fillBar(m, many, 5, PROG_INFO, PROG_INFO);
    TEST_ASSERT_EQUAL(PROG_CODEX, m.prog[0]);
    TEST_ASSERT_EQUAL(PROG_INFO, m.prog[3]);
    TEST_ASSERT_EQUAL(3, m.pressed);
    // Nothing open: only start + tray.
    BarState e;
    fillBar(e, many, 0, PROG_NONE, PROG_NONE);
    for (int i = 0; i < kSlots; i++) TEST_ASSERT_EQUAL(PROG_NONE, e.prog[i]);
    TEST_ASSERT_EQUAL(ICON_CLAWD, progIcon(PROG_CODEX));
    TEST_ASSERT_EQUAL(ICON_WEATHER, progIcon(PROG_FORECAST));
    TEST_ASSERT_EQUAL(ICON_INFO, progIcon(PROG_INFO));
    TEST_ASSERT_EQUAL(PROG_CLAUDE, progOf("claude"));             // case-insensitive like /api/channel
    TEST_ASSERT_EQUAL(PROG_NONE, progOf("Home"));
    TEST_ASSERT_EQUAL(PROG_NONE, progOf("Attention"));
    TEST_ASSERT_EQUAL_STRING("Forecast", progName(PROG_FORECAST));
    // Start button rounding: 5,3,2,1,1, 0×16, 1,1,2,3,5.
    TEST_ASSERT_EQUAL(5, startInset(0));
    TEST_ASSERT_EQUAL(0, startInset(5));
    TEST_ASSERT_EQUAL(0, startInset(20));
    TEST_ASSERT_EQUAL(1, startInset(21));
    TEST_ASSERT_EQUAL(5, startInset(25));
}

// P-2026-11-26.15: weather skill on → tray from x 176 with the weather icon,
// only 3 window buttons (P-2026-11-26.21: no balloon any more).
void test_tray_weather_and_balloon() {
    using namespace XPCore;
    TEST_ASSERT_EQUAL(196, trayX(false));
    TEST_ASSERT_EQUAL(176, trayX(true));
    TEST_ASSERT_EQUAL(4, slotsFor(false));
    TEST_ASSERT_EQUAL(3, slotsFor(true));
    // 4 open with the weather tray: the last 3, slot 3 empty (it would overlap the tray).
    const int8_t four[] = {PROG_CLAUDE, PROG_CODEX, PROG_WEATHER, PROG_CLOCK};
    BarState s;
    fillBar(s, four, 4, PROG_CLOCK, PROG_CLOCK, slotsFor(true));
    TEST_ASSERT_EQUAL(PROG_CODEX, s.prog[0]);
    TEST_ASSERT_EQUAL(PROG_CLOCK, s.prog[2]);
    TEST_ASSERT_EQUAL(PROG_NONE, s.prog[3]);
    TEST_ASSERT_EQUAL(2, s.pressed);
    TEST_ASSERT_TRUE(buttonX(2) + kBtnW <= kTrayXWeather);
}

// P-2026-11-26.16 (XP-Open): the title bar zooms between the taskbar button and
// (0, 0, 240×22) in 4 steps (rects of XP-Open-2.dc.html for slot 0); every
// window but the desktop / night / cards comes up through its empty frame.
void test_window_open_zoom_and_frame() {
    using namespace XPCore;
    const int16_t want[4][4] = {{57, 174, 70, 20}, {43, 130, 113, 21}, {28, 87, 155, 21}, {14, 43, 198, 22}};
    for (int i = 1; i <= 4; i++) {
        Rect r = zoomRect(0, i);
        TEST_ASSERT_EQUAL(want[i - 1][0], r.x);
        TEST_ASSERT_EQUAL(want[i - 1][1], r.y);
        TEST_ASSERT_EQUAL(want[i - 1][2], r.w);
        TEST_ASSERT_EQUAL(want[i - 1][3], r.h);
    }
    TEST_ASSERT_TRUE(zoomRect(2, 1).x > zoomRect(0, 1).x);      // later slots start further right
    TEST_ASSERT_TRUE(framesFirst("Claude"));
    TEST_ASSERT_TRUE(framesFirst("Clock"));
    TEST_ASSERT_TRUE(framesFirst("Info"));
    TEST_ASSERT_FALSE(framesFirst("Home"));
    TEST_ASSERT_FALSE(framesFirst("Attention"));
    TEST_ASSERT_FALSE(framesFirst("Night"));
    TEST_ASSERT_FALSE(framesFirst(nullptr));
    WinFrame f = frameOf("Weather");
    TEST_ASSERT_EQUAL_STRING("Thời tiết", f.title);
    TEST_ASSERT_EQUAL(ICON_WEATHER, f.icon);
    TEST_ASSERT_FALSE(f.status);      // P-2026-11-26.17: the property sheet has no status bar
    TEST_ASSERT_FALSE(frameOf("Claude").status);
    TEST_ASSERT_EQUAL_STRING("AI hôm nay", frameOf("AI").title);
    // Slot of a program among the last [slots] open windows.
    const int8_t open[] = {PROG_CLAUDE, PROG_CODEX, PROG_WEATHER, PROG_CLOCK};
    TEST_ASSERT_EQUAL(3, slotOf(open, 4, PROG_CLOCK, 4));
    TEST_ASSERT_EQUAL(-1, slotOf(open, 4, PROG_CLAUDE, 3));    // scrolled off with the weather tray
    TEST_ASSERT_EQUAL(0, slotOf(open, 4, PROG_CODEX, 3));
    // File Download paper and the hourglass: one step per 200 ms.
    TEST_ASSERT_EQUAL(60, paperX(0));
    TEST_ASSERT_EQUAL(160, paperX(5));
    TEST_ASSERT_EQUAL(40, paperY(2));
    TEST_ASSERT_EQUAL(48, paperY(5));
    TEST_ASSERT_EQUAL(3, hourglassFrame(7));
    TEST_ASSERT_EQUAL(0, hourglassFrame(8));
}

// L-4: the TLS gate = largest block ≥ 12 000 and free heap ≥ 20 000. The
// numbers measured on the device after an OTA soft restart (largest block
// 15 456–19 304, free ~23.5 K) pass; real shortage does not.
void test_tls_heap_gate() {
    using namespace FetchPolicy;
    TEST_ASSERT_TRUE(tlsHeapOk(23528, 15456));    // soft restart: fetches succeeded on the device
    TEST_ASSERT_TRUE(tlsHeapOk(21104, 20624));    // after a power cycle
    TEST_ASSERT_FALSE(tlsHeapOk(23528, 11999));   // no block for BearSSL's largest allocation
    TEST_ASSERT_FALSE(tlsHeapOk(19999, 19000));   // not enough heap for the ~25 K handshake
    TEST_ASSERT_TRUE(tlsHeapOk(kTlsMinFree, kTlsMinBlock));
}

// P-2026-11-26.17 XP-Real: Date and Time calendar (weeks from Monday) and the
// screen saver's jump.
void test_calendar_and_saver() {
    using namespace XPCore;
    // November 2026: day 1 is a Sunday → 6 days of October first (26..31).
    TEST_ASSERT_EQUAL(6, leadingDays(0));
    CalCell c = calCell(0, 2026, 11, 0);
    TEST_ASSERT_EQUAL(26, c.day); TEST_ASSERT_FALSE(c.inMonth);
    c = calCell(6, 2026, 11, 0);
    TEST_ASSERT_EQUAL(1, c.day); TEST_ASSERT_TRUE(c.inMonth);
    c = calCell(35, 2026, 11, 0);
    TEST_ASSERT_EQUAL(30, c.day); TEST_ASSERT_TRUE(c.inMonth);
    c = calCell(36, 2026, 11, 0);
    TEST_ASSERT_EQUAL(1, c.day); TEST_ASSERT_FALSE(c.inMonth);
    TEST_ASSERT_EQUAL(29, daysIn(2028, 2));
    TEST_ASSERT_EQUAL(28, daysIn(2026, 2));
    TEST_ASSERT_EQUAL(0, leadingDays(1));                       // a Monday starts the grid
    // January: the leading days come from December of the year before.
    c = calCell(0, 2027, 1, 5);                                 // 1/1/2027 is a Friday
    TEST_ASSERT_EQUAL(28, c.day);
    for (uint32_t r = 0; r < 200; r += 7) {
        int x, y;
        saverSpot(14, 22, r * 2654435761u, r * 40503u + 11, x, y);
        TEST_ASSERT_TRUE(x >= 6 && x <= 64 && y >= 6 && y <= 134);
        TEST_ASSERT_TRUE((x - 14) * (x - 14) + (y - 22) * (y - 22) >= 900);
    }
}

void test_xp_progress_blocks_and_marquee() {
    using namespace XPCore;
    // XP-Claude-A weekly bar 220×14 at (10,102), padY 2: blocks 22×8 from (13,105), gap 2.
    Blocks b = blocks(10, 102, 220, 14, 2);
    TEST_ASSERT_EQUAL(13, b.x0); TEST_ASSERT_EQUAL(105, b.y0);
    TEST_ASSERT_EQUAL(22, b.w);  TEST_ASSERT_EQUAL(8, b.h);
    TEST_ASSERT_EQUAL(2, b.gap); TEST_ASSERT_EQUAL(22, b.lastW);
    // Session bar 208×7 at (16,151): 21×3 from (18,153), gap 1, last 28.
    b = blocks(16, 151, 208, 7);
    TEST_ASSERT_EQUAL(18, b.x0); TEST_ASSERT_EQUAL(153, b.y0);
    TEST_ASSERT_EQUAL(21, b.w);  TEST_ASSERT_EQUAL(3, b.h);
    TEST_ASSERT_EQUAL(1, b.gap); TEST_ASSERT_EQUAL(28, b.lastW);
    // XP-Home 120×14 at (70,134), default padY 1: 10×10 from (73,136), last 18.
    b = blocks(70, 134, 120, 14);
    TEST_ASSERT_EQUAL(73, b.x0); TEST_ASSERT_EQUAL(136, b.y0);
    TEST_ASSERT_EQUAL(10, b.w);  TEST_ASSERT_EQUAL(10, b.h); TEST_ASSERT_EQUAL(18, b.lastW);
    // XP-AI 90×12 at (18,164): gap 2, 7×8 from (21,166), last 12.
    b = blocks(18, 164, 90, 12);
    TEST_ASSERT_EQUAL(2, b.gap);
    TEST_ASSERT_EQUAL(21, b.x0); TEST_ASSERT_EQUAL(166, b.y0);
    TEST_ASSERT_EQUAL(7, b.w);   TEST_ASSERT_EQUAL(8, b.h); TEST_ASSERT_EQUAL(12, b.lastW);
    // XP-Codex 220×14 at (10,102): 22×10 from (13,104).
    b = blocks(10, 102, 220, 14);
    TEST_ASSERT_EQUAL(104, b.y0); TEST_ASSERT_EQUAL(10, b.h); TEST_ASSERT_EQUAL(22, b.w);
    // XP-Attention-Progress 180×14 at (30,166): 17×10 from (33,168), last 22.
    b = blocks(30, 166, 180, 14);
    TEST_ASSERT_EQUAL(33, b.x0); TEST_ASSERT_EQUAL(168, b.y0);
    TEST_ASSERT_EQUAL(17, b.w);  TEST_ASSERT_EQUAL(10, b.h); TEST_ASSERT_EQUAL(22, b.lastW);
    // Loading box 140×14 at (50,116), padY 2: cells 13×8 on a 15 pitch from (53,119).
    b = blocks(50, 116, 140, 14, 2);
    TEST_ASSERT_EQUAL(53, b.x0); TEST_ASSERT_EQUAL(119, b.y0);
    TEST_ASSERT_EQUAL(13, b.w);  TEST_ASSERT_EQUAL(8, b.h); TEST_ASSERT_EQUAL(2, b.gap);
    // Same lighting rule as pixelBar: block i when pct > i·11.11.
    TEST_ASSERT_TRUE(blockLit(1, 0));
    TEST_ASSERT_FALSE(blockLit(0, 0));
    TEST_ASSERT_TRUE(blockLit(89, 8));
    TEST_ASSERT_FALSE(blockLit(38, 4));
    // Marquee: 3 lit cells, head enters left, leaves right, period 11 steps.
    TEST_ASSERT_TRUE(marqueeLit(0, 0));
    TEST_ASSERT_FALSE(marqueeLit(0, 1));
    TEST_ASSERT_TRUE(marqueeLit(5, 3));
    TEST_ASSERT_TRUE(marqueeLit(5, 5));
    TEST_ASSERT_FALSE(marqueeLit(5, 6));
    TEST_ASSERT_TRUE(marqueeLit(10, 8));
    TEST_ASSERT_FALSE(marqueeLit(10, 7));
    TEST_ASSERT_TRUE(marqueeLit(11, 0));     // wraps
    // Status bar divider 8 px left of the right text (XP-Home: 98 px → x 125).
    TEST_ASSERT_EQUAL(125, statusDividerX(98));
    TEST_ASSERT_EQUAL(146, statusDividerX(77));
    // Right text room: XP-AI "CL 2G 14P · CX 3NG" (126 px) beside "Dùng Claude" (77).
    TEST_ASSERT_TRUE(statusRightMax(77) >= 126);
    TEST_ASSERT_EQUAL(215, statusRightMax(0));
    TEST_ASSERT_EQUAL(120, statusRightMax(160));       // never below 120 while the left can give
    // Boot box: 3 of 6 lanes, enters left, leaves right, period 8 (XP-Splash = step 3).
    TEST_ASSERT_TRUE(bootLit(3, 1)); TEST_ASSERT_TRUE(bootLit(3, 3));
    TEST_ASSERT_FALSE(bootLit(3, 0)); TEST_ASSERT_FALSE(bootLit(3, 4));
    TEST_ASSERT_TRUE(bootLit(0, 0)); TEST_ASSERT_FALSE(bootLit(0, 1));
    TEST_ASSERT_TRUE(bootLit(7, 5)); TEST_ASSERT_FALSE(bootLit(7, 4));
    TEST_ASSERT_TRUE(bootLit(8, 0));                    // wraps
}

void test_clock_ampm_vietnamese() {
    TEST_ASSERT_EQUAL_STRING("SA", ClockFmt::ampm(0));
    TEST_ASSERT_EQUAL_STRING("SA", ClockFmt::ampm(11));
    TEST_ASSERT_EQUAL_STRING("CH", ClockFmt::ampm(12));
    TEST_ASSERT_EQUAL_STRING("CH", ClockFmt::ampm(23));
}

// ── Project board ─────────────────────────────────────────────────────────

static Attention::HookEvent hev(const char* ev, const char* cwd, const char* ty = "", const char* tool = "") {
    Attention::HookEvent e; e.event = ev; e.cwd = cwd; e.type = ty; e.tool = tool; return e;
}

void test_projects_follow_hook_events() {
    Projects::Board b; Projects::clearAll(b);
    const uint32_t t = 1000000;
    TEST_ASSERT_TRUE(Projects::noteHook(b, Attention::AGENT_CLAUDE, hev("UserPromptSubmit", "/src/glimmer"), t));
    TEST_ASSERT_TRUE(Projects::noteHook(b, Attention::AGENT_CLAUDE,
                     hev("Notification", "/src/glimmer", "permission_prompt", "Bash"), t + 5));
    int ord[Projects::kMax];
    TEST_ASSERT_EQUAL(1, Projects::ordered(b, ord, t + 6));
    const Projects::Entry& x = b.e[ord[0]];
    TEST_ASSERT_EQUAL_STRING("glimmer", x.project);
    TEST_ASSERT_EQUAL(Projects::P_APPROVAL, x.state);
    TEST_ASSERT_EQUAL_STRING("Bash", x.detail);
    // Approved → working → done; DONE stays for hours, unlike the 20 s card.
    Projects::noteHook(b, Attention::AGENT_CLAUDE, hev("PostToolUse", "/src/glimmer", "", "Bash"), t + 9);
    TEST_ASSERT_EQUAL(Projects::P_WORKING, b.e[ord[0]].state);
    Projects::noteHook(b, Attention::AGENT_CLAUDE, hev("Stop", "/src/glimmer"), t + 60);
    TEST_ASSERT_EQUAL(Projects::P_DONE, b.e[ord[0]].state);
    TEST_ASSERT_EQUAL(1, Projects::ordered(b, ord, t + 60 + 3600));
    TEST_ASSERT_EQUAL(0, Projects::ordered(b, ord, t + 60 + Projects::kKeepS));
}

void test_projects_order_idle_and_eviction() {
    Projects::Board b; Projects::clearAll(b);
    const uint32_t t = 2000000;
    Projects::noteHook(b, Attention::AGENT_CLAUDE, hev("Stop", "/a/done"), t);
    Projects::noteHook(b, Attention::AGENT_CODEX,  hev("PostToolUse", "/a/busy"), t + 1);
    Projects::noteHook(b, Attention::AGENT_CLAUDE, hev("Notification", "/a/ask", "idle_prompt"), t + 2);
    int ord[Projects::kMax];
    TEST_ASSERT_EQUAL(3, Projects::ordered(b, ord, t + 3));
    TEST_ASSERT_EQUAL_STRING("ask",  b.e[ord[0]].project);     // waiting on you first
    TEST_ASSERT_EQUAL_STRING("busy", b.e[ord[1]].project);
    TEST_ASSERT_EQUAL_STRING("done", b.e[ord[2]].project);
    // A working project with no event for 30 min is hidden (agent gone quiet).
    TEST_ASSERT_EQUAL(2, Projects::ordered(b, ord, t + 1 + Projects::kIdleS));
    // Full board (kMax sessions): the stalest entry makes room.
    static const char* more[] = {"/a/p4", "/a/p5", "/a/p6", "/a/p7", "/a/p8", "/a/p9"};
    for (int i = 0; i < 6; i++) Projects::noteHook(b, Attention::AGENT_CLAUDE, hev("Stop", more[i]), t + 10 + i);
    bool hasDone = false, hasLast = false;
    for (auto& x : b.e) { if (!strcmp(x.project, "done")) hasDone = true; if (!strcmp(x.project, "p9")) hasLast = true; }
    TEST_ASSERT_FALSE(hasDone);
    TEST_ASSERT_TRUE(hasLast);
}

// Two sessions in one repo are one row; the most urgent session wins, so one
// finishing doesn't hide the other still running.
void test_projects_sessions_merge_per_project() {
    Projects::Board b; Projects::clearAll(b);
    const uint32_t t = 2500000;
    Attention::HookEvent app = hev("PostToolUse", "C:/src/glimmer", "", "Bash");
    app.session = "sess-app";
    Attention::HookEvent design = hev("PostToolUse", "C:/src/glimmer", "", "Edit");
    design.session = "sess-design";
    Attention::HookEvent zidex = hev("PostToolUse", "C:/src/zidex", "", "Read");
    zidex.session = "sess-zidex";
    Projects::noteHook(b, Attention::AGENT_CLAUDE, app, t);
    Projects::noteHook(b, Attention::AGENT_CLAUDE, design, t + 1);
    Projects::noteHook(b, Attention::AGENT_CLAUDE, zidex, t + 2);
    int ord[Projects::kMax], cnt[Projects::kMax];
    TEST_ASSERT_EQUAL(2, Projects::ordered(b, ord, t + 3, cnt));       // glimmer + zidex
    int g = !strcmp(b.e[ord[0]].project, "glimmer") ? 0 : 1;
    TEST_ASSERT_EQUAL_STRING("glimmer", b.e[ord[g]].project);
    TEST_ASSERT_EQUAL(2, cnt[g]);                                      // two sessions behind it
    // The design session stops: glimmer still shows running (app is working).
    design.event = "Stop";
    Projects::noteHook(b, Attention::AGENT_CLAUDE, design, t + 4);
    Projects::ordered(b, ord, t + 5, cnt);
    g = !strcmp(b.e[ord[0]].project, "glimmer") ? 0 : 1;
    TEST_ASSERT_EQUAL(Projects::P_WORKING, b.e[ord[g]].state);
    // The app session asks for approval: glimmer becomes the top row.
    app.event = "Notification"; app.type = "permission_prompt";
    Projects::noteHook(b, Attention::AGENT_CLAUDE, app, t + 6);
    Projects::ordered(b, ord, t + 7, cnt);
    TEST_ASSERT_EQUAL_STRING("glimmer", b.e[ord[0]].project);
    TEST_ASSERT_EQUAL(Projects::P_APPROVAL, b.e[ord[0]].state);
}

// (L-5) A session left waiting on another computer (it left the network, so
// its next event never came) must not pin the project to "Cần duyệt": a newer
// session of the same project and agent, active ≥ kSupersedeS after it, wins;
// and any wait with no event for kWaitS is dropped.
void test_projects_stale_wait_released() {
    Projects::Board b; Projects::clearAll(b);
    const uint32_t t = 3000000;
    Attention::HookEvent oldPc = hev("Notification", "C:/src/glimmer", "permission_prompt", "Bash");
    oldPc.session = "sess-pc-a";
    Attention::HookEvent newPc = hev("PostToolUse", "D:/work/glimmer", "", "Edit");
    newPc.session = "sess-pc-b";
    Projects::noteHook(b, Attention::AGENT_CLAUDE, oldPc, t);
    int ord[Projects::kMax];
    // A parallel session busy a few minutes later: the approval still shows.
    Projects::noteHook(b, Attention::AGENT_CLAUDE, newPc, t + 60);
    TEST_ASSERT_EQUAL(1, Projects::ordered(b, ord, t + 61));
    TEST_ASSERT_EQUAL(Projects::P_APPROVAL, b.e[ord[0]].state);
    // The other session is still active ≥ 10 min after the wait's last event:
    // the stale approval steps aside, the row follows the live session.
    Projects::noteHook(b, Attention::AGENT_CLAUDE, newPc, t + Projects::kSupersedeS);
    TEST_ASSERT_EQUAL(1, Projects::ordered(b, ord, t + Projects::kSupersedeS + 1));
    TEST_ASSERT_EQUAL(Projects::P_WORKING, b.e[ord[0]].state);
    // Another agent in the same repo doesn't release Claude's wait.
    Projects::Board c; Projects::clearAll(c);
    Projects::noteHook(c, Attention::AGENT_CLAUDE, oldPc, t);
    Attention::HookEvent codex = hev("PostToolUse", "D:/work/glimmer", "", "Bash");
    codex.session = "codex-1";
    Projects::noteHook(c, Attention::AGENT_CODEX, codex, t + Projects::kSupersedeS + 5);
    Projects::ordered(c, ord, t + Projects::kSupersedeS + 6);
    TEST_ASSERT_EQUAL(Projects::P_APPROVAL, c.e[ord[0]].state);
    // Alone, a wait with no event for kWaitS is dropped (survives a reboot otherwise).
    Projects::Board d; Projects::clearAll(d);
    Projects::noteHook(d, Attention::AGENT_CLAUDE, oldPc, t);
    TEST_ASSERT_EQUAL(1, Projects::ordered(d, ord, t + Projects::kWaitS - 1));
    TEST_ASSERT_EQUAL(0, Projects::ordered(d, ord, t + Projects::kWaitS));
}

void test_projects_from_pushed_cards() {
    Projects::Board b; Projects::clearAll(b);
    Attention::Item it;
    Attention::copyStr(it.project, sizeof(it.project), "api");
    it.kind = Attention::K_PROGRESS; it.progress = 62;
    TEST_ASSERT_TRUE(Projects::noteItem(b, it, 3000000));
    int ord[Projects::kMax];
    TEST_ASSERT_EQUAL(1, Projects::ordered(b, ord, 3000001));
    TEST_ASSERT_EQUAL_STRING("62%", b.e[ord[0]].detail);
    Attention::Item sys; Attention::copyStr(sys.id, sizeof(sys.id), "sys:0:1");
    Attention::copyStr(sys.project, sizeof(sys.project), "x"); sys.kind = Attention::K_ERROR;
    TEST_ASSERT_FALSE(Projects::noteItem(b, sys, 3000002));     // device notices stay off the board
}

// R-SK-1 / R-SK-2 (design 2026-11-25.3): several skills on, at least one; channels of enabled
// skills + system channels rotate; the dock shows one tab per enabled skill.
void test_skill_filter_and_default() {
    TEST_ASSERT_TRUE(Skill::known("agent"));
    TEST_ASSERT_TRUE(Skill::known("weather"));
    TEST_ASSERT_TRUE(Skill::known("clock"));
    TEST_ASSERT_FALSE(Skill::known("music"));
    TEST_ASSERT_FALSE(Skill::known(nullptr));
    char on[48];
    Skill::normalise("clock,music,agent,clock", on, sizeof(on), true);
    TEST_ASSERT_EQUAL_STRING("agent,clock", on);                 // kAll order, unknown + dupes dropped
    Skill::normalise("", on, sizeof(on), true);
    TEST_ASSERT_EQUAL_STRING(Skill::kDefaultOn, on);             // old config → everything on
    Skill::normalise("music", on, sizeof(on), false);
    TEST_ASSERT_EQUAL_STRING("", on);                            // caller rejects: at least one
    TEST_ASSERT_TRUE(Skill::inList("agent,weather", "weather"));
    TEST_ASSERT_FALSE(Skill::inList("agent,weather", "weath"));
    TEST_ASSERT_EQUAL_STRING("weather", Skill::first("weather,clock"));
    TEST_ASSERT_TRUE(Skill::shows(nullptr, "clock"));            // system channel (Info, Attention…)
    TEST_ASSERT_TRUE(Skill::shows("agent", "agent,clock"));
    TEST_ASSERT_FALSE(Skill::shows("weather", "agent,clock"));   // Weather/Forecast off
}

void test_taskbar_buttons_follow_enabled_skills() {
    using namespace XPCore;
    TEST_ASSERT_EQUAL(101, buttonX(1));   // x 71 + 30k
    // Ảnh (P-2026-11-25.7): tab 2, off by default.
    TEST_ASSERT_TRUE(Skill::known("photo"));
    TEST_ASSERT_FALSE(Skill::inList(Skill::kDefaultOn, "photo"));
    TEST_ASSERT_EQUAL(BTN_PHOTO, buttonFor("Photo"));
    TEST_ASSERT_EQUAL(161, buttonX(3));   // the 4th window at x 161
    char on[48];
    Skill::normalise("clock,photo,agent", on, sizeof(on), true);
    TEST_ASSERT_EQUAL_STRING("agent,photo,clock", on);
}


// P-2026-11-26.14: open windows sent by the app; a channel opened without it is adopted.
void test_windows_adopt_and_prune() {
    using namespace XPCore;
    Control::Windows w;
    Control::adopt(w, PROG_CLAUDE);
    Control::adopt(w, PROG_WEATHER);
    TEST_ASSERT_EQUAL(2, w.n);
    TEST_ASSERT_EQUAL(PROG_WEATHER, w.top);
    Control::adopt(w, PROG_CLAUDE);                  // already open: no reorder (XP taskbar)
    TEST_ASSERT_EQUAL(PROG_CLAUDE, w.open[0]);
    TEST_ASSERT_EQUAL(PROG_CLAUDE, w.top);
    w.minMask = 1u << PROG_WEATHER;
    Control::adopt(w, PROG_WEATHER);                 // restored
    TEST_ASSERT_EQUAL(0, w.minMask);
    Control::adopt(w, PROG_NONE);                    // the desktop is not a window
    TEST_ASSERT_EQUAL(2, w.n);
    Control::prune(w, [](int p) { return p != PROG_WEATHER; });
    TEST_ASSERT_EQUAL(1, w.n);
    TEST_ASSERT_EQUAL(PROG_NONE, w.top);
    Control::addOpen(w, PROG_CLAUDE);                // no duplicates
    Control::addOpen(w, PROG_NONE);
    TEST_ASSERT_EQUAL(1, w.n);
}

// P-2026-11-29.44 XP-DeskXP: the system icons (Tài liệu của tôi · Máy tính · Nơi mạng), then the shortcuts Claude /
// Codex (agent pack); grid x 40 / 112, rows y 4 / 64 / 116 / 166; the trash in its corner; no icon per pack.
void test_desk_icons_follow_skills() {
    using namespace XPCore;
    DeskIcon ic[kDeskMax];
    int n = deskIcons("agent,photo,weather,clock,fun", ic);
    TEST_ASSERT_EQUAL(6, n);
    TEST_ASSERT_EQUAL(kDeskDocs, ic[0].prog);     TEST_ASSERT_EQUAL(40, ic[0].cx); TEST_ASSERT_EQUAL(4, ic[0].y);
    TEST_ASSERT_EQUAL(kDeskComputer, ic[1].prog); TEST_ASSERT_EQUAL(64, ic[1].y);
    TEST_ASSERT_EQUAL(kDeskNet, ic[2].prog);      TEST_ASSERT_EQUAL(116, ic[2].y);
    TEST_ASSERT_EQUAL(PROG_CLAUDE, ic[3].prog);   TEST_ASSERT_EQUAL(40, ic[3].cx); TEST_ASSERT_EQUAL(166, ic[3].y);
    TEST_ASSERT_EQUAL(PROG_CODEX, ic[4].prog);    TEST_ASSERT_EQUAL(112, ic[4].cx); TEST_ASSERT_EQUAL(4, ic[4].y);
    // P-2026-11-29.36 XP-Desk-BinCorner: the trash in the bottom-right corner, icon (190, 158).
    TEST_ASSERT_EQUAL(kDeskTrash, ic[5].prog);  TEST_ASSERT_EQUAL(158, ic[5].y);  TEST_ASSERT_EQUAL(206, ic[5].cx);
    TEST_ASSERT_TRUE(deskSystem(kDeskNet));
    TEST_ASSERT_FALSE(deskSystem(kDeskTrash));
    TEST_ASSERT_EQUAL(31, deskLabelDy(kDeskDocs));
    TEST_ASSERT_EQUAL(2, deskLabelLines(kDeskDocs));
    TEST_ASSERT_EQUAL(24, deskLabelDy(PROG_CODEX));
    // Forecast is the Weather window's tab: one program.
    TEST_ASSERT_EQUAL(PROG_WEATHER, progOf("Forecast"));
    TEST_ASSERT_EQUAL_STRING("Thời tiết", frameOf("Forecast").title);
    n = deskIcons("weather", ic);                    // no agent pack: no shortcuts, the system icons stay
    TEST_ASSERT_EQUAL(4, n);
    TEST_ASSERT_EQUAL(kDeskNet, ic[2].prog);
    TEST_ASSERT_EQUAL(kDeskTrash, ic[3].prog);
    TEST_ASSERT_EQUAL(158, ic[3].y);
    // Trạng thái kết nối: a system program with its own taskbar button.
    TEST_ASSERT_EQUAL(PROG_NETSTAT, progOf("NetStatus"));
    TEST_ASSERT_EQUAL_STRING("Trạng thái kết nối", frameOf("NetStatus").title);
    TEST_ASSERT_EQUAL(ICON_NET, progIcon(PROG_NETSTAT));
    TEST_ASSERT_EQUAL(BTN_NONE, buttonFor("NetStatus"));
    explorerIcon() = ICON_DOCS;
    TEST_ASSERT_EQUAL_STRING("Tài liệu của tôi", frameOf("Explorer").title);
    explorerIcon() = ICON_NET;
    TEST_ASSERT_EQUAL_STRING("Kết nối mạng", frameOf("Explorer").title);
    explorerIcon() = ICON_COMPUTER;
}

// P-2026-11-26.14 XP-Menu: sizes from the sources, kept inside y ≤ 213.
void test_menu_geometry() {
    using namespace XPCore;
    TEST_ASSERT_EQUAL(166, menuW(MENU_DESKTOP));
    TEST_ASSERT_EQUAL(127, menuH(MENU_DESKTOP));
    TEST_ASSERT_EQUAL(128, menuW(MENU_WINDOW));
    TEST_ASSERT_EQUAL(113, menuH(MENU_WINDOW));
    int x = 200, y = 180;
    menuClamp(MENU_DESKTOP, x, y);
    TEST_ASSERT_EQUAL(74, x);
    TEST_ASSERT_EQUAL(87, y);
    // Start menu (P-2026-11-26.20): covers (0, 0)–(239, 213), never moved.
    TEST_ASSERT_EQUAL(240, menuW(MENU_START));
    TEST_ASSERT_EQUAL(214, menuH(MENU_START));
    x = 50; y = 40;
    menuClamp(MENU_START, x, y);
    TEST_ASSERT_EQUAL(0, x);
    TEST_ASSERT_EQUAL(0, y);
    x = 71; y = 100;                                 // window menu from the Claude button
    menuClamp(MENU_WINDOW, x, y);
    TEST_ASSERT_EQUAL(71, x);
    TEST_ASSERT_EQUAL(100, y);
}


// P-2026-11-26.22: Ngày và Giờ touched from the app.
void test_clock_props_core() {
    using namespace ClockCore;
    char b[12];
    monthShort(11, b); TEST_ASSERT_EQUAL_STRING("Thg 11", b);
    monthShort(3, b);  TEST_ASSERT_EQUAL_STRING("Thg 3", b);
    gmtParen(420, b);  TEST_ASSERT_EQUAL_STRING("(GMT+07:00)", b);
    gmtParen(-180, b); TEST_ASSERT_EQUAL_STRING("(GMT-03:00)", b);
    gmtParen(330, b);  TEST_ASSERT_EQUAL_STRING("(GMT+05:30)", b);
    TEST_ASSERT_EQUAL(8, zoneIndex(420));          // Hà Nội
    TEST_ASSERT_EQUAL(-1, zoneIndex(345));         // not listed
    TEST_ASSERT_EQUAL(21, mapColumn(420));         // round((105 + 180) / 13.33)
    TEST_ASSERT_EQUAL(14, mapColumn(0));
    TEST_ASSERT_EQUAL(5, mapColumn(-480));         // 4.5 rounds up
    TEST_ASSERT_TRUE(isLand(1, 20));               // Asia
    TEST_ASSERT_FALSE(isLand(1, 0));               // sea
    TEST_ASSERT_TRUE(isLand(5, 21));               // the 4th span of row 5
    TEST_ASSERT_EQUAL(3, maxTop(LIST_MONTH));
    TEST_ASSERT_EQUAL(3, clampTop(LIST_MONTH, 9));
    TEST_ASSERT_EQUAL(0, clampTop(LIST_NONE, 2));
    int ty, th;
    thumb(LIST_MONTH, 0, 89, 97, ty, th);
    TEST_ASSERT_EQUAL(72, th);
    TEST_ASSERT_EQUAL(89, ty);
    thumb(LIST_MONTH, 3, 89, 97, ty, th);
    TEST_ASSERT_EQUAL(89 + 97 - 72, ty);
    TEST_ASSERT_EQUAL(0, wdayOf(2026, 11, 1));     // 1/11/2026 is a Sunday
    TEST_ASSERT_EQUAL(4, wdayOf(2026, 11, 26));    // Thursday
    TEST_ASSERT_EQUAL(4, wdayOf(2024, 2, 29));
}

// ── Photos (P-2026-11-25.7) ─────────────────────────────────────────────────

// SOI, APP0 (JFIF), DQT, SOFn (w×h, 3 comps), then a few scan bytes.
static size_t makeJpeg(uint8_t* b, uint8_t sof, uint16_t w, uint16_t h) {
    size_t n = 0;
    auto put = [&](std::initializer_list<int> v) { for (int x : v) b[n++] = (uint8_t)x; };
    put({0xFF, 0xD8});
    put({0xFF, 0xE0, 0x00, 0x10, 'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1, 0, 0});
    put({0xFF, 0xDB, 0x00, 0x43, 0x00});
    for (int i = 0; i < 64; i++) b[n++] = 1;
    put({0xFF, 0xFF, sof, 0x00, 0x11, 0x08, h >> 8, h & 0xFF, w >> 8, w & 0xFF, 3,
         1, 0x22, 0, 2, 0x11, 1, 3, 0x11, 1});
    put({0xFF, 0xDA, 0x00, 0x0C});
    return n;
}

void test_photo_jpeg_header_check() {
    uint8_t b[200];
    using namespace Photos;
    // Baseline 188×188, fed one byte at a time (upload chunk boundaries anywhere).
    size_t n = makeJpeg(b, 0xC0, 188, 188);
    JpegSniffer a;
    for (size_t i = 0; i < n; i++) a.feed(b + i, 1);
    TEST_ASSERT_EQUAL(JPEG_OK, a.verdict());
    TEST_ASSERT_EQUAL(188, a.width());
    // Whole buffer at once, same answer; later bytes don't change it.
    JpegSniffer w; TEST_ASSERT_EQUAL(JPEG_OK, w.feed(b, n));
    TEST_ASSERT_EQUAL(JPEG_OK, w.feed((const uint8_t*)"junk", 4));
    // Progressive, wrong size (w ≠ h too), not a JPEG, cut before the SOF.
    n = makeJpeg(b, 0xC2, 188, 188);
    JpegSniffer p; TEST_ASSERT_EQUAL(JPEG_PROGRESSIVE, p.feed(b, n));
    n = makeJpeg(b, 0xC0, 240, 188);
    JpegSniffer z; TEST_ASSERT_EQUAL(JPEG_BAD_SIZE, z.feed(b, n));
    TEST_ASSERT_EQUAL(240, z.width()); TEST_ASSERT_EQUAL(188, z.height());
    const uint8_t png[] = {0x89, 'P', 'N', 'G'};
    JpegSniffer q; TEST_ASSERT_EQUAL(JPEG_NOT_JPEG, q.feed(png, sizeof(png)));
    n = makeJpeg(b, 0xC0, 188, 188);
    JpegSniffer t; TEST_ASSERT_EQUAL(JPEG_PENDING, t.feed(b, 30));
    TEST_ASSERT_EQUAL(JPEG_TRUNCATED, t.finish());
    TEST_ASSERT_EQUAL_STRING("progressive", verdictCode(JPEG_PROGRESSIVE));
}

void test_photo_names_order_and_rotation() {
    using namespace Photos;
    TEST_ASSERT_EQUAL_UINT32(3, idOf("p3.jpg"));
    TEST_ASSERT_EQUAL_UINT32(120, idOf("p120.jpg"));
    TEST_ASSERT_EQUAL_UINT32(0, idOf("../config.json"));
    TEST_ASSERT_EQUAL_UINT32(0, idOf("p03.jpg"));
    TEST_ASSERT_EQUAL_UINT32(0, idOf("p3.jpg/x"));
    TEST_ASSERT_EQUAL_UINT32(0, idOf("p.jpg"));
    TEST_ASSERT_EQUAL_UINT32(0, idOf("up.tmp"));
    TEST_ASSERT_EQUAL_UINT32(0, idOf(nullptr));
    char nm[16]; nameOf(42, nm, sizeof(nm));
    TEST_ASSERT_EQUAL_STRING("p42.jpg", nm);

    // Directory order is arbitrary; the list is upload (numeric) order.
    uint32_t ids[kMax]; int n = 0;
    n = insertId(ids, n, 10); n = insertId(ids, n, 2); n = insertId(ids, n, 9);
    n = insertId(ids, n, 9);                                  // duplicate
    TEST_ASSERT_EQUAL(3, n);
    TEST_ASSERT_EQUAL_UINT32(2, ids[0]); TEST_ASSERT_EQUAL_UINT32(9, ids[1]);
    TEST_ASSERT_EQUAL_UINT32(10, ids[2]);
    TEST_ASSERT_EQUAL_UINT32(11, nextId(ids, n));
    n = removeId(ids, n, 9);
    TEST_ASSERT_EQUAL(2, n); TEST_ASSERT_EQUAL_UINT32(10, ids[1]);
    TEST_ASSERT_EQUAL(2, removeId(ids, n, 77));
    TEST_ASSERT_EQUAL_UINT32(1, nextId(ids, 0));
    for (uint32_t k = 20; k < 40; k++) n = insertId(ids, n, k);
    TEST_ASSERT_EQUAL(kMax, n);                               // capped

    // Rotation: none shown yet → first; wraps; clamps after a delete.
    TEST_ASSERT_EQUAL(-1, nextIndex(-1, 0));
    TEST_ASSERT_EQUAL(0, nextIndex(-1, 3));
    TEST_ASSERT_EQUAL(1, nextIndex(0, 3));
    TEST_ASSERT_EQUAL(0, nextIndex(2, 3));
    TEST_ASSERT_EQUAL(0, nextIndex(5, 3));
}

// Sample photos (s<N>.jpg, like XP's Sample Pictures): their own names and
// list, never mistaken for a user photo and vice versa.
void test_photo_sample_names() {
    using namespace Photos;
    TEST_ASSERT_EQUAL_UINT32(2, idOf("s2.jpg", kSamplePrefix));
    TEST_ASSERT_EQUAL_UINT32(0, idOf("s2.jpg"));                 // not a user photo
    TEST_ASSERT_EQUAL_UINT32(0, idOf("p2.jpg", kSamplePrefix));
    TEST_ASSERT_EQUAL_UINT32(0, idOf("s02.jpg", kSamplePrefix));
    TEST_ASSERT_EQUAL_UINT32(0, idOf("s2.jpg/../x", kSamplePrefix));
    char nm[16]; nameOf(7, nm, sizeof(nm), kSamplePrefix);
    TEST_ASSERT_EQUAL_STRING("s7.jpg", nm);
    uint32_t ids[kMaxSamples]; int n = 0;
    for (uint32_t k = 1; k <= kMaxSamples + 3; k++) n = insertId(ids, n, k, kMaxSamples);
    TEST_ASSERT_EQUAL(kMaxSamples, n);                           // capped at its own size
    TEST_ASSERT_EQUAL_UINT32(1, ids[0]);
    TEST_ASSERT_EQUAL_UINT32(kMaxSamples, ids[kMaxSamples - 1]);
}

void test_photo_room_limits() {
    using namespace Photos;
    const uint32_t blk = 8192;
    TEST_ASSERT_EQUAL(ROOM_OK, room(0, 30000, 300000, blk));
    TEST_ASSERT_EQUAL(ROOM_FULL, room(kMax, 1, 300000, blk));
    TEST_ASSERT_EQUAL(ROOM_TOO_BIG, room(0, kMaxBytes + 1, 300000, blk));
    TEST_ASSERT_EQUAL(ROOM_OK, room(0, kMaxBytes, 300000, blk));
    // 64 KB reserve + one block of slack must stay free after the photo.
    TEST_ASSERT_EQUAL(ROOM_NO_SPACE, room(0, 30000, kReserveBytes + blk + 29999, blk));
    TEST_ASSERT_EQUAL(ROOM_OK, room(0, 30000, kReserveBytes + blk + 30000, blk));
    TEST_ASSERT_EQUAL_STRING("no_space", roomCode(ROOM_NO_SPACE));
}

// ── Desktop wallpaper (P-2026-11-26.12) ─────────────────────────────────────

void test_wallpaper_header_and_fallback() {
    uint8_t b[200];
    using namespace Photos;
    // Exactly 240×214 baseline; a photo-sized or swapped one is refused.
    size_t n = makeJpeg(b, 0xC0, 240, 214);
    JpegSniffer ok(Wallpaper::kW, Wallpaper::kH);
    TEST_ASSERT_EQUAL(JPEG_OK, ok.feed(b, n));
    JpegSniffer photo;                                   // photos still want 188²
    TEST_ASSERT_EQUAL(JPEG_BAD_SIZE, photo.feed(b, n));
    n = makeJpeg(b, 0xC0, 214, 240);
    JpegSniffer swapped(Wallpaper::kW, Wallpaper::kH);
    TEST_ASSERT_EQUAL(JPEG_BAD_SIZE, swapped.feed(b, n));
    n = makeJpeg(b, 0xC2, 240, 214);
    JpegSniffer prog(Wallpaper::kW, Wallpaper::kH);
    TEST_ASSERT_EQUAL(JPEG_PROGRESSIVE, prog.feed(b, n));
    // ≤ 40 KB, same free-space reserve as the photos.
    TEST_ASSERT_EQUAL(ROOM_OK, Wallpaper::room(40960, 300000, 8192));
    TEST_ASSERT_EQUAL(ROOM_TOO_BIG, Wallpaper::room(40961, 300000, 8192));
    TEST_ASSERT_EQUAL(ROOM_NO_SPACE, Wallpaper::room(30000, 30000 + 8192 + kReserveBytes - 1, 8192));
    // Fallback runs: 214 rows of exactly 240 px, palette indices in range.
    int i = 0;
    for (int y = 0; y < Desk::kDeskH; y++) {
        int x = 0;
        while (x < Desk::kDeskW) {
            TEST_ASSERT_TRUE(i < Desk::kDeskRunCount);
            TEST_ASSERT_TRUE(Desk::kDeskRuns[2 * i] < Desk::kDeskPalN);
            TEST_ASSERT_TRUE(Desk::kDeskRuns[2 * i + 1] > 0);
            x += Desk::kDeskRuns[2 * i + 1];
            i++;
        }
        TEST_ASSERT_EQUAL(Desk::kDeskW, x);
    }
    TEST_ASSERT_EQUAL(Desk::kDeskRunCount, i);
    TEST_ASSERT_EQUAL_HEX16(0x1ABA, Desk::kDeskPal[Desk::kDeskRuns[0]]);   // top band #1A55D0
}

// ── App remote control (design 2026-11-26.5) ────────────────────────────────

void test_control_prev_and_pause() {
    using namespace Control;
    TEST_ASSERT_EQUAL(-1, prevIndex(0, 0));
    TEST_ASSERT_EQUAL(2, prevIndex(0, 3));        // wraps to the last
    TEST_ASSERT_EQUAL(0, prevIndex(1, 3));
    TEST_ASSERT_EQUAL(0, prevIndex(0, 1));
    TEST_ASSERT_EQUAL(2, prevIndex(7, 3));        // out of range → last

    // Pause freezes the slide clock; resume continues from there (R-DK-4).
    Rotation r;
    uint32_t last = 1000, slide = 10000;
    TEST_ASSERT_EQUAL_UINT32(4000, elapsed(r, 5000, last));
    pause(r, 5000, last, slide);
    TEST_ASSERT_TRUE(r.paused);
    TEST_ASSERT_EQUAL_UINT32(4000, elapsed(r, 60000, last));   // frozen
    pause(r, 9000, last, slide);                                // idempotent
    TEST_ASSERT_EQUAL_UINT32(4000, r.frozen);
    TEST_ASSERT_EQUAL_UINT32(6000, slideLeft(elapsed(r, 60000, last), slide));
    last = resume(r, 60000, last);
    TEST_ASSERT_FALSE(r.paused);
    TEST_ASSERT_EQUAL_UINT32(56000, last);
    TEST_ASSERT_EQUAL_UINT32(5000, elapsed(r, 61000, last));
    TEST_ASSERT_EQUAL_UINT32(56000, resume(r, 70000, last));   // not paused: unchanged
    // A manual switch while paused: still paused, at the slide's start.
    pause(r, 62000, last, slide);
    restart(r);
    TEST_ASSERT_TRUE(r.paused);
    TEST_ASSERT_EQUAL_UINT32(0, elapsed(r, 99000, 99000));
    // Pausing an overdue slide (a card held the screen) caps at the slide.
    Rotation o; pause(o, 50000, 0, slide);
    TEST_ASSERT_EQUAL_UINT32(slide, o.frozen);
    TEST_ASSERT_EQUAL_UINT32(0, slideLeft(o.frozen, slide));
    TEST_ASSERT_EQUAL_UINT32(0, slideLeft(5, 0));
    // Wrap-around of millis().
    TEST_ASSERT_EQUAL_UINT32(20, elapsed(Rotation(), 10, 0xFFFFFFF6u));
}

void test_control_screen_off_wake() {
    using namespace Control;
    Attention::Item it;
    it.used = true;
    it.kind = Attention::K_SUCCESS;
    TEST_ASSERT_FALSE(wakesScreen(it));
    it.kind = Attention::K_APPROVAL; TEST_ASSERT_TRUE(wakesScreen(it));
    it.kind = Attention::K_INPUT;    TEST_ASSERT_TRUE(wakesScreen(it));
    it.kind = Attention::K_PROGRESS; TEST_ASSERT_FALSE(wakesScreen(it));
    it.urgent = true;                TEST_ASSERT_TRUE(wakesScreen(it));
    it.urgent = false;
    it.kind = Attention::K_ERROR;    TEST_ASSERT_TRUE(wakesScreen(it));     // user's red card
    strcpy(it.id, "sys:0:1");        TEST_ASSERT_FALSE(wakesScreen(it));    // device notice
    strcpy(it.id, "x");
    it.agent = Attention::AGENT_CLAUDE; TEST_ASSERT_FALSE(wakesScreen(it)); // agent error
    TEST_ASSERT_EQUAL(0, brightness(80, true, false));
    TEST_ASSERT_EQUAL(80, brightness(80, true, true));
    TEST_ASSERT_EQUAL(80, brightness(80, false, false));
}

// P-2026-11-26.13: intro once (GIF timings rounded up to the 200 ms tick), then the typing loop.
void test_clawd_work_timing() {
    using namespace ClawdWork;
    TEST_ASSERT_EQUAL_UINT32(3000, introTotalMs());
    for (int i = 0; i < kIntroFrames; i++) TEST_ASSERT_EQUAL_UINT16(0, kIntroMs[i] % 200);
    TEST_ASSERT_EQUAL_UINT8(0, slotAt(0));          // stands facing us
    TEST_ASSERT_EQUAL_UINT8(0, slotAt(399));
    TEST_ASSERT_EQUAL_UINT8(1, slotAt(400));        // wiggle
    TEST_ASSERT_EQUAL_UINT8(9, slotAt(2999));       // last intro frame: lands
    TEST_ASSERT_EQUAL_UINT8(10, slotAt(3000));      // typing loop
    TEST_ASSERT_EQUAL_UINT8(11, slotAt(3200));
    TEST_ASSERT_EQUAL_UINT8(12, slotAt(3400));
    TEST_ASSERT_EQUAL_UINT8(10, slotAt(3600));      // loops, never back to the intro
    TEST_ASSERT_EQUAL_UINT8(10, slotAt(3000 + 600UL * 1000));
    // Every slot exists in the generated bitmaps; the intro starts on frame 0 (GIF 0).
    for (int i = 0; i < kIntroFrames; i++) TEST_ASSERT_TRUE(kIntroSlot[i] < ClawdWorkBits::kFrames);
    for (int i = 0; i < kLoopFrames; i++)  TEST_ASSERT_TRUE(kLoopSlot[i] < ClawdWorkBits::kFrames);
    TEST_ASSERT_EQUAL_INT(13, ClawdWorkBits::kRows);
    TEST_ASSERT_EQUAL_INT(23, ClawdWorkBits::kCols);
}

// ── Setup-AP QR (R-WF-4) ─────────────────────────────────────────────────────

static void test_setup_qr_payload_is_open_wifi() {
    char b[64];
    TEST_ASSERT_TRUE(SetupQr::payload(b, sizeof(b), "glimmer-setup"));
    TEST_ASSERT_EQUAL_STRING("WIFI:T:nopass;S:glimmer-setup;;", b);
    TEST_ASSERT_TRUE(strlen(b) <= SetupQr::kMaxBytes);
}

static void test_setup_qr_payload_escapes_and_refuses_overflow() {
    char b[64];
    TEST_ASSERT_TRUE(SetupQr::payload(b, sizeof(b), "a;b:c"));
    TEST_ASSERT_EQUAL_STRING("WIFI:T:nopass;S:a\\;b\\:c;;", b);
    TEST_ASSERT_FALSE(SetupQr::payload(b, sizeof(b), ""));
    TEST_ASSERT_EQUAL_STRING("", b);
    TEST_ASSERT_FALSE(SetupQr::payload(b, 20, "glimmer-setup"));      // buffer too small
    TEST_ASSERT_EQUAL_STRING("", b);
    TEST_ASSERT_FALSE(SetupQr::payload(b, sizeof(b), "a-very-long-network-name-xx")); // > one v3 code
}

static bool finderAt(QRCode& q, int x0, int y0) {
    for (int y = 0; y < 7; y++)
        for (int x = 0; x < 7; x++) {
            bool ring = x == 0 || y == 0 || x == 6 || y == 6;
            bool core = x >= 2 && x <= 4 && y >= 2 && y <= 4;
            if (qrcode_getModule(&q, x0 + x, y0 + y) != (ring || core)) return false;
        }
    return true;
}

static void test_setup_qr_encodes_v3_with_finders() {
    char b[64];
    SetupQr::payload(b, sizeof(b), "glimmer-setup");
    uint8_t buf[128];
    TEST_ASSERT_EQUAL_UINT16(106, qrcode_getBufferSize(SetupQr::kVersion));   // display.cpp buf[106]
    QRCode q;
    TEST_ASSERT_EQUAL_INT(0, qrcode_initText(&q, buf, SetupQr::kVersion, ECC_MEDIUM, b));
    TEST_ASSERT_EQUAL_UINT8(SetupQr::kModules, q.size);
    const int e = q.size - 7;
    TEST_ASSERT_TRUE(finderAt(q, 0, 0));
    TEST_ASSERT_TRUE(finderAt(q, e, 0));
    TEST_ASSERT_TRUE(finderAt(q, 0, e));
    TEST_ASSERT_EQUAL_INT(148, SetupQr::tileSide(4));
}

// ── Mouse cursor (R-DK-17, app = mouse, device = screen) ────────────────────

template <int H>
static void checkRows(const char* const (&rows)[H], const CursorCore::Glyph& g) {
    TEST_ASSERT_EQUAL(H, g.h);
    TEST_ASSERT_TRUE(H <= CursorCore::kMaxH && g.w <= CursorCore::kMaxW);
    for (int r = 0; r < H; r++) {
        TEST_ASSERT_EQUAL_MESSAGE(g.w, (int)strlen(rows[r]), rows[r]);    // every row the glyph's width
        for (const char* c = rows[r]; *c; c++) TEST_ASSERT_TRUE(*c == 'B' || *c == 'W' || *c == '.');
        TEST_ASSERT_EQUAL_UINT16(0, g.blk[r] & g.wht[r]);
    }
    TEST_ASSERT_TRUE(g.hx < g.w && g.hy < g.h);
}

void test_cursor_glyphs_and_packets() {
    using namespace CursorCore;
    checkRows(kArrowRows, kGlyphs[SHAPE_ARROW]);
    checkRows(kHandRows,  kGlyphs[SHAPE_HAND]);
    // P-2026-11-27.24: wait = the arrow in a 21×22 box, hotspot at the tip; the glass runs 4 × 200 ms.
    TEST_ASSERT_EQUAL(kWaitW, kGlyphs[SHAPE_WAIT].w);
    TEST_ASSERT_EQUAL(kWaitH, kGlyphs[SHAPE_WAIT].h);
    TEST_ASSERT_TRUE(kWaitH <= kMaxH);
    TEST_ASSERT_EQUAL_UINT16(kGlyphs[SHAPE_ARROW].blk[18], kGlyphs[SHAPE_WAIT].blk[18]);
    TEST_ASSERT_EQUAL_UINT16(0, kGlyphs[SHAPE_WAIT].blk[21]);
    TEST_ASSERT_EQUAL(0, waitFrame(199));
    TEST_ASSERT_EQUAL(1, waitFrame(200));
    TEST_ASSERT_EQUAL(0, waitFrame(800));
    TEST_ASSERT_EQUAL_UINT16(0x8000, kGlyphs[SHAPE_ARROW].blk[0]);        // the tip: column 0, black
    TEST_ASSERT_TRUE(boxOf(10, 10, kGlyphs[SHAPE_NONE]).empty());

    // Round trip; anything else is dropped.
    Packet k; k.seq = 0xBEEF; k.x = 239; k.y = 0; k.shape = SHAPE_HAND;
    uint8_t b[kPacketLen]; encode(k, b);
    Packet r;
    TEST_ASSERT_TRUE(parse(b, sizeof(b), r));
    TEST_ASSERT_EQUAL_UINT16(0xBEEF, r.seq); TEST_ASSERT_EQUAL(239, r.x); TEST_ASSERT_EQUAL(0, r.y);
    TEST_ASSERT_EQUAL(SHAPE_HAND, r.shape);
    TEST_ASSERT_FALSE(parse(b, 7, r));
    b[6] = 240; TEST_ASSERT_FALSE(parse(b, sizeof(b), r));                  // off the panel
    encode(k, b); b[3] = SHAPE_COUNT; TEST_ASSERT_FALSE(parse(b, sizeof(b), r));
    encode(k, b); b[2] = 2; TEST_ASSERT_FALSE(parse(b, sizeof(b), r));     // another version
    encode(k, b); b[0] = 'X'; TEST_ASSERT_FALSE(parse(b, sizeof(b), r));

    // Sequence wraps; a late (reordered) packet is older.
    TEST_ASSERT_TRUE(newer(5, 4));
    TEST_ASSERT_TRUE(newer(2, 0xFFFE));
    TEST_ASSERT_FALSE(newer(4, 5));
    TEST_ASSERT_FALSE(newer(7, 7));
    // A late packet is dropped; the app reopening (counting from 0) is taken.
    TEST_ASSERT_FALSE(stillCurrent(4990, 5000));
    TEST_ASSERT_TRUE(stillCurrent(0, 30000));
    TEST_ASSERT_TRUE(stillCurrent(5001, 5000));
}

// R-DK-20: the app's power button. Off → shutting down → off; on → boot →
// on; a press during the other transition turns around.
void test_power_button_states() {
    using namespace Control;
    PowerState p;
    TEST_ASSERT_EQUAL(POWER_ON, p.p);
    TEST_ASSERT_FALSE(requestPower(p, true, 0));                 // already on
    TEST_ASSERT_TRUE(requestPower(p, false, 1000));
    TEST_ASSERT_EQUAL(POWER_SHUTTING, p.p);
    TEST_ASSERT_FALSE(advancePower(p, 1000 + kShutMs - 1));
    TEST_ASSERT_TRUE(advancePower(p, 1000 + kShutMs));
    TEST_ASSERT_EQUAL(POWER_OFF, p.p);
    TEST_ASSERT_EQUAL_STRING("off", powerName(p.p));
    TEST_ASSERT_FALSE(requestPower(p, false, 5000));             // already off
    TEST_ASSERT_TRUE(requestPower(p, true, 6000));
    TEST_ASSERT_EQUAL(POWER_BOOTING, p.p);
    TEST_ASSERT_TRUE(requestPower(p, false, 6100));              // off while booting: shuts down
    TEST_ASSERT_EQUAL(POWER_SHUTTING, p.p);
    TEST_ASSERT_TRUE(requestPower(p, true, 6200));               // on while shutting: boots again
    TEST_ASSERT_TRUE(advancePower(p, 6200 + kBootMs));
    // P-2026-11-27.24: boot screen, then the welcome screen 1 s (still "booting"), then on.
    TEST_ASSERT_EQUAL(POWER_WELCOME, p.p);
    TEST_ASSERT_EQUAL_STRING("booting", powerName(p.p));
    TEST_ASSERT_TRUE(powerScreen(p.p));
    TEST_ASSERT_FALSE(advancePower(p, 6200 + kBootMs + kWelcomeMs - 1));
    TEST_ASSERT_TRUE(advancePower(p, 6200 + kBootMs + kWelcomeMs));
    TEST_ASSERT_EQUAL(POWER_ON, p.p);
    TEST_ASSERT_EQUAL_STRING("on", powerName(p.p));
    TEST_ASSERT_FALSE(powerScreen(p.p));
}

// P-2026-11-27.24 Tắt máy tính › Khởi động lại: shutting, then the boot screen (not off).
void test_power_restart() {
    using namespace Control;
    PowerState p;
    TEST_ASSERT_TRUE(requestRestart(p, 100));
    TEST_ASSERT_EQUAL(POWER_SHUTTING, p.p);
    TEST_ASSERT_FALSE(requestRestart(p, 200));                   // already going down
    TEST_ASSERT_TRUE(advancePower(p, 100 + kShutMs));
    TEST_ASSERT_EQUAL(POWER_BOOTING, p.p);
    TEST_ASSERT_TRUE(advancePower(p, 100 + kShutMs + kBootMs));
    TEST_ASSERT_TRUE(advancePower(p, 100 + kShutMs + kBootMs + kWelcomeMs));
    TEST_ASSERT_EQUAL(POWER_ON, p.p);
    // Off pressed while restarting: it stays off.
    TEST_ASSERT_TRUE(requestRestart(p, 10000));
    TEST_ASSERT_TRUE(requestPower(p, false, 10100));
    TEST_ASSERT_TRUE(advancePower(p, 10000 + kShutMs));
    TEST_ASSERT_EQUAL(POWER_OFF, p.p);
    TEST_ASSERT_FALSE(powerScreen(p.p));
}

// P-2026-11-27.24 XP-Pointer: Start menu rows / sub-menu / Tắt máy tính / hot buttons under the cursor.
static PointerCore::StartInputs startIn(const char* skills, bool showAgents = false,
                                       std::initializer_list<int> recent = {}) {
    PointerCore::StartInputs si;
    si.in = XPCore::installedOf(skills, showAgents);
    int k = 0;
    for (int p : recent) si.recent[k++] = (int8_t)p;
    return si;
}

void test_pointer_start_menu() {
    using namespace PointerCore;
    StartLayout L;
    startLayout(startIn("agent,weather,clock"), L);
    // P-2026-11-29.36: Claude, Codex, 2 most used (Thời tiết, Đồng hồ — filled) 30 tall, All, Ảnh · Máy tính ·
    // Cài đặt · Trợ giúp (P-2026-11-29.42) · Tìm kiếm · Chạy... (P-2026-11-29.45), Đăng xuất · Tắt máy.
    TEST_ASSERT_EQUAL(13, L.n);
    TEST_ASSERT_EQUAL(S_HELP, L.item[8]);
    TEST_ASSERT_EQUAL(119, L.row[8].y);
    TEST_ASSERT_EQUAL(S_SEARCH, L.item[9]);
    TEST_ASSERT_EQUAL(140, L.row[9].y);
    TEST_ASSERT_EQUAL(startIndexOf(L, S_RUN), startHit(L, false, 190, 170));
    TEST_ASSERT_EQUAL(S_WEATHER, L.item[2]);
    TEST_ASSERT_EQUAL(S_CLOCK, L.item[3]);
    TEST_ASSERT_EQUAL(99, L.row[2].y);                           // first row under the pinned two
    TEST_ASSERT_EQUAL(129, L.row[3].y);
    TEST_ASSERT_EQUAL(30, L.row[2].h);
    TEST_ASSERT_EQUAL(2, startHit(L, false, 28, 105));           // "Thời tiết"
    TEST_ASSERT_EQUAL(0, startHit(L, false, 60, 40));            // pinned Claude
    TEST_ASSERT_EQUAL(-1, startHit(L, false, 60, 96));           // the separator under the pins
    TEST_ASSERT_EQUAL(startIndexOf(L, S_SETTINGS), startHit(L, false, 180, 95));
    TEST_ASSERT_EQUAL(-1, startHit(L, false, 180, 82));          // right-column separator
    TEST_ASSERT_EQUAL(startIndexOf(L, S_TURNOFF), startHit(L, false, 190, 200));
    TEST_ASSERT_EQUAL(startIndexOf(L, S_LOGOFF), startHit(L, false, 30, 200));
    // All Programs (P-2026-11-29.33): Claude, Codex, AI, Xu hướng, Thời tiết, Đồng hồ — no Thêm / gỡ, no folders
    // (Giải trí off); (144, 2, 96 × 4 + 20n).
    TEST_ASSERT_EQUAL(6, L.subN);
    TEST_ASSERT_EQUAL(4 + 20 * 6, L.subBox.h);
    TEST_ASSERT_EQUAL(2, L.subBox.y);
    TEST_ASSERT_EQUAL(144, L.subBox.x);
    TEST_ASSERT_EQUAL(96, L.subBox.w);
    TEST_ASSERT_EQUAL(-1, startHit(L, true, 180, 95));
    TEST_ASSERT_EQUAL(SUB_AI, L.sub[subHit(L, true, 180, 4 + 40 + 5)]);
    TEST_ASSERT_EQUAL(SUB_CLOCK, L.sub[subHit(L, true, 180, 4 + 100 + 5)]);
    TEST_ASSERT_EQUAL(-1, folderRowOf(L, F_GAMES));
    TEST_ASSERT_EQUAL(-1, subHit(L, false, 180, 105));
    // Agent off: programs from y 38.
    startLayout(startIn("photo"), L);
    TEST_ASSERT_EQUAL(S_PHOTO, L.item[0]);
    TEST_ASSERT_EQUAL(38, L.row[0].y);
}

// P-2026-11-27.25: the 3 programs opened last; every program in All Programs, moved up when tall.
void test_start_recent_and_full_sub_menu() {
    using namespace XPCore;
    using namespace PointerCore;
    int8_t r[kRecentN] = {PROG_NONE, PROG_NONE, PROG_NONE};
    noteRecent(r, PROG_CLAUDE);                                  // pinned: not counted
    noteRecent(r, PROG_FORECAST);                                // = Thời tiết
    noteRecent(r, PROG_MINES);
    noteRecent(r, PROG_TREND);
    noteRecent(r, PROG_MINES);                                   // again: to the front
    TEST_ASSERT_EQUAL(PROG_MINES, r[0]);
    TEST_ASSERT_EQUAL(PROG_TREND, r[1]);
    TEST_ASSERT_EQUAL(PROG_WEATHER, r[2]);
    noteRecent(r, PROG_CLOCK);                                   // the oldest falls out
    TEST_ASSERT_EQUAL(PROG_CLOCK, r[0]);
    TEST_ASSERT_EQUAL(PROG_MINES, r[1]);
    TEST_ASSERT_EQUAL(PROG_TREND, r[2]);
    // Shown: installed only (fun off → no Dò mìn), filled in order Ảnh, Thời tiết, …
    int8_t rows[kRecentN];
    TEST_ASSERT_EQUAL(3, recentRows(r, installedOf("agent,photo,clock", false), rows));
    TEST_ASSERT_EQUAL(PROG_CLOCK, rows[0]);
    TEST_ASSERT_EQUAL(PROG_TREND, rows[1]);
    TEST_ASSERT_EQUAL(PROG_PHOTO, rows[2]);
    TEST_ASSERT_EQUAL(1, recentRows(r, installedOf("clock", false), rows));
    // Everything on (P-2026-11-29.33 XP-Start-Folders): Phụ kiện ▸, Trò chơi ▸, then 8 programs → (144, 2, 96 × 204).
    StartLayout L;
    startLayout(startIn("agent,photo,weather,clock,fun", true), L);
    TEST_ASSERT_EQUAL(10, L.subN);
    TEST_ASSERT_EQUAL(2, L.subBox.y);
    TEST_ASSERT_EQUAL(204, L.subBox.h);
    TEST_ASSERT_EQUAL(205, L.subBox.y + L.subBox.h - 1);          // bottom edge
    TEST_ASSERT_EQUAL(SUB_ACCESSORIES, L.sub[0]);
    TEST_ASSERT_EQUAL(SUB_GAMES, L.sub[1]);
    TEST_ASSERT_EQUAL(SUB_CLAUDE, L.sub[2]);
    TEST_ASSERT_EQUAL(SUB_CLOCK, L.sub[9]);
    TEST_ASSERT_EQUAL(4 + 20 * 9, L.subRow[9].y);
    TEST_ASSERT_EQUAL(PROG_AGENTS, progOfSub(L.sub[6]));
    TEST_ASSERT_EQUAL(PROG_NONE, progOfSub(L.sub[1]));            // a folder opens nothing by itself
    TEST_ASSERT_EQUAL(F_GAMES, folderOfSub(L.sub[1]));
    // P-2026-11-29.35: 2 programs each, A–Z — Trò chơi = Dò mìn, Xếp bài; Phụ kiện = Ghi chú, Máy tính bỏ túi.
    TEST_ASSERT_EQUAL(PROG_MINES, folderProg(F_GAMES, 0));
    TEST_ASSERT_EQUAL(PROG_FREECELL, folderProg(F_GAMES, 1));    // P-2026-11-29.41: Dò mìn · FreeCell · Xếp bài
    TEST_ASSERT_EQUAL(PROG_SOL, folderProg(F_GAMES, 2));
    TEST_ASSERT_EQUAL(3, folderItems(F_GAMES));
    TEST_ASSERT_EQUAL(PROG_NOTE, folderProg(F_ACCESSORIES, 0));
    TEST_ASSERT_EQUAL(PROG_CALC, folderProg(F_ACCESSORIES, 1));
    // Its menu opens to the left, level with the folder: (5, 22, 140 × 44), rows (6, 24 / 44, 138 × 20).
    const PointerCore::Rect b = folderBox(L, F_GAMES);
    TEST_ASSERT_EQUAL(5, b.x);
    TEST_ASSERT_EQUAL(22, b.y);
    TEST_ASSERT_EQUAL(140, b.w);
    TEST_ASSERT_EQUAL(64, b.h);                                     // P-2026-11-29.41: 3 games
    TEST_ASSERT_EQUAL(0, folderHit(L, true, F_GAMES, 20, 30));
    TEST_ASSERT_EQUAL(1, folderHit(L, true, F_GAMES, 20, 50));
    TEST_ASSERT_EQUAL(2, folderHit(L, true, F_GAMES, 20, 70));
    TEST_ASSERT_EQUAL(-1, folderHit(L, true, F_GAMES, 20, 85));    // its bottom border
    TEST_ASSERT_EQUAL(-1, folderHit(L, true, F_NONE, 20, 30));
    TEST_ASSERT_EQUAL(-1, startHit(L, true, 60, 40, F_GAMES));     // Claude's row under the folder menu
    TEST_ASSERT_EQUAL(1, startHit(L, true, 60, 88, F_GAMES));      // below it (3 games, to y 86): Codex
    TEST_ASSERT_EQUAL(0, startHit(L, true, 60, 40));
    // Giải trí off: no folders.
    startLayout(startIn("agent,photo,weather,clock", true), L);
    TEST_ASSERT_EQUAL(8, L.subN);
    TEST_ASSERT_EQUAL(164, L.subBox.h);
    TEST_ASSERT_EQUAL(-1, folderRowOf(L, F_ACCESSORIES));
    TEST_ASSERT_EQUAL(0, folderBox(L, F_ACCESSORIES).w);
}

// P-2026-11-29.36 XP's menu bar (shared) and Xếp bài › Trò chơi.
void test_menu_bar() {
    const uint8_t tm[5] = {3, 8, 3, 6, 8};                       // Tệp · Tùy chọn · Xem · Cửa sổ · Trợ giúp
    TEST_ASSERT_EQUAL(2, XPCore::menuBarX(tm, 0));
    TEST_ASSERT_EQUAL(31, XPCore::menuBarX(tm, 1));
    TEST_ASSERT_EQUAL(174, XPCore::menuBarX(tm, 4));
    TEST_ASSERT_EQUAL(4, XPCore::menuBarHit(tm, 5, 200, 30));
    TEST_ASSERT_EQUAL(-1, XPCore::menuBarHit(tm, 5, 200, 45));
    TEST_ASSERT_EQUAL(0, XPCore::menuBarHit(Sol::kMenuChars, 2, 20, 30));
    // P-2026-11-29.37: Xếp bài › Trò chơi is a drop-down now.
    Drop::Ctx c{};
    InputCore::Scene s;
    s.menu = XPCore::MENU_DROP;
    s.drop = Drop::M_SOL_GAME;
    const Drop::Built sg = Drop::build(Drop::M_SOL_GAME, c);
    TEST_ASSERT_EQUAL(2, sg.x); TEST_ASSERT_EQUAL(39, sg.y); TEST_ASSERT_EQUAL(112, sg.w);
    TEST_ASSERT_EQUAL(86, sg.h);
    InputCore::Action a = InputCore::leftClick(s, 30, 39 + 2 + 8, false);
    TEST_ASSERT_EQUAL(InputCore::ACT_DROP, a.kind);
    TEST_ASSERT_EQUAL(Drop::L_NEWGAME, a.arg);
    TEST_ASSERT_EQUAL(XPCore::PROG_SOL, a.prog);
    TEST_ASSERT_EQUAL(InputCore::ACT_NONE, InputCore::leftClick(s, 30, 39 + 2 + 17 + 7 + 8, false).kind);   // Rút bài
    a = InputCore::leftClick(s, 30, 39 + 2 + 3 * 17 + 2 * 7 + 8, false);
    TEST_ASSERT_EQUAL(Drop::L_EXIT, a.arg);
}

static InputCore::Scene deskScene(const char* skills);

// P-2026-11-29.41 XP-FreeCell: Microsoft's deals, the moves, the cards going up, win / no move, Hoàn tác.
void test_freecell() {
    using namespace FreeCell;
    Game g{};
    deal(g, 1);
    // Game #1, first row: J♦ 2♦ 9♥ J♣ 5♦ 7♥ 7♣ 5♥ (ours: suit 0 ♠, 1 ♥, 2 ♣, 3 ♦; card = suit × 13 + rank − 1).
    const uint8_t row[8] = {3 * 13 + 10, 3 * 13 + 1, 1 * 13 + 8, 2 * 13 + 10, 3 * 13 + 4, 1 * 13 + 6, 2 * 13 + 6, 1 * 13 + 4};
    for (int k = 0; k < 8; k++) TEST_ASSERT_EQUAL(row[k], at(g.t, P_COL0 + k, 0));
    for (int k = 0; k < 8; k++) TEST_ASSERT_EQUAL(k < 4 ? 7 : 6, size(g, P_COL0 + k));
    bool seen[52] = {};
    for (int i = 0; i < 52; i++) seen[g.t.cards[i]] = true;
    for (int i = 0; i < 52; i++) TEST_ASSERT_TRUE(seen[i]);
    TEST_ASSERT_EQUAL(52, left(g));
    // Geometry: cells / foundations y 44, columns x 4 + 29k from y 90.
    TEST_ASSERT_EQUAL(0, pileAt(10, 50));
    TEST_ASSERT_EQUAL(P_FOUND0, pileAt(4 + 29 * 4 + 5, 50));
    TEST_ASSERT_EQUAL(P_COL0 + 2, pileAt(4 + 58 + 5, 150));
    TEST_ASSERT_EQUAL(-1, pileAt(4 + 28, 150));                  // the 1-px gap between columns
    TEST_ASSERT_EQUAL(12, stepOf(7));
    TEST_ASSERT_EQUAL(83 / 19, stepOf(20));
    // A move to a free cell, then Hoàn tác puts it back.
    Table before = g.t;
    TEST_ASSERT_EQUAL(R_SELECT, click(g, 4 + 5, 150, false));      // column 0's bottom card
    TEST_ASSERT_EQUAL(R_MOVED, click(g, 10, 50, false));           // → cell 0
    TEST_ASSERT_EQUAL(1, size(g, P_CELL0));
    TEST_ASSERT_TRUE(g.canUndo);
    undo(g);
    TEST_ASSERT_EQUAL(0, memcmp(&before, &g.t, sizeof(Table)));
    // Double click → the first free cell.
    TEST_ASSERT_EQUAL(R_MOVED, click(g, 4 + 29 + 5, 150, true));
    TEST_ASSERT_EQUAL(1, size(g, P_CELL0));
    // Stacking: one lower, the other colour; foundations: ace first, same suit up.
    TEST_ASSERT_TRUE(stacks(1 * 13 + 4, 2 * 13 + 5));             // 5♥ on 6♣
    TEST_ASSERT_FALSE(stacks(1 * 13 + 4, 3 * 13 + 5));            // 5♥ on 6♦: same colour
    Game f{};
    f.t.start[P_COUNT] = 0;
    // A won table: everything on the foundations except the four kings in the columns → they go up, win.
    for (int p = 0; p <= P_COUNT; p++) f.t.start[p] = 0;
    int n = 0;
    for (int s = 0; s < 4; s++) {
        f.t.start[P_FOUND0 + s] = (uint8_t)n;
        for (int r = 0; r < 12; r++) f.t.cards[n++] = (uint8_t)(s * 13 + r);
    }
    for (int p = P_COL0; p <= P_COUNT; p++) f.t.start[p] = (uint8_t)n;
    for (int s = 0; s < 4; s++) { f.t.cards[n++] = (uint8_t)(s * 13 + 12); f.t.start[P_COL0 + s + 1] = (uint8_t)n; }
    for (int p = P_COL0 + 5; p <= P_COUNT; p++) f.t.start[p] = (uint8_t)n;
    TEST_ASSERT_EQUAL(4, left(f));
    settle(f);
    TEST_ASSERT_EQUAL(0, left(f));
    TEST_ASSERT_EQUAL(BOX_WIN, f.box);
    // Runs: (free + 1) × 2^empty, the target not counted.
    Game e{};
    deal(e, 1);
    TEST_ASSERT_EQUAL(5, maxRun(e, false));
}

// P-2026-11-29.43 XP-WallStretch: a photo stretched 188 → 240 (nearest), 13 rows cut top and bottom.
void test_wall_stretch() {
    using namespace Wallpaper;
    TEST_ASSERT_EQUAL(240, stretchAt(188, 188, 240));
    TEST_ASSERT_EQUAL(0, stretchAt(0, 188, 240));
    TEST_ASSERT_EQUAL(1, stretchAt(1, 188, 240));
    TEST_ASSERT_EQUAL(2, stretchAt(2, 188, 240));                 // pixel 1 covers 1 column, pixel 3 two
    TEST_ASSERT_EQUAL(5, stretchAt(4, 188, 240));
    uint16_t px[16 * 16], out[kStretchMax * kStretchMax];
    for (int i = 0; i < 256; i++) px[i] = (uint16_t)i;
    int dx, dy, dw, dh;
    stretchBlock(px, 16, 16, 0, 0, 188, 240, kStretchCrop, out, dx, dy, dw, dh);
    TEST_ASSERT_EQUAL(0, dx); TEST_ASSERT_EQUAL(-13, dy);
    TEST_ASSERT_EQUAL(20, dw); TEST_ASSERT_EQUAL(20, dh);
    TEST_ASSERT_EQUAL(0, out[0]);                                  // (0, 0) → (0, 0)
    TEST_ASSERT_EQUAL(1, out[1]);
    TEST_ASSERT_EQUAL(3, out[4]);                                  // source 3 → columns 3..4
    TEST_ASSERT_EQUAL(15, out[19]);                                // the last column = source 15
    TEST_ASSERT_EQUAL(16 * 15 + 15, out[19 * 20 + 19]);
    // The last block (x 176..187, 12 wide) ends at column 240; the bottom row of the photo lands at 240 − 13 = 227 > 213.
    stretchBlock(px, 12, 12, 176, 176, 188, 240, kStretchCrop, out, dx, dy, dw, dh);
    TEST_ASSERT_EQUAL(224, dx); TEST_ASSERT_EQUAL(240 - 224, dw);
    TEST_ASSERT_EQUAL(240 - 13, dy + dh);
    // The 1/4 preview: 47 → 60, 3 rows cut.
    stretchBlock(px, 4, 4, 0, 0, 47, 60, 3, out, dx, dy, dw, dh);
    TEST_ASSERT_EQUAL(-3, dy); TEST_ASSERT_EQUAL(5, dw);
}

// P-2026-11-29.42 XP-Help: the pages' blob, lines and heights, links, history, the scroll.
struct HelpRd { uint8_t operator()(uint16_t o) const { return Help::kHelpText[o]; } };
void test_help() {
    using namespace Help;
    const HelpRd rd;
    const uint16_t a = kHelpStart[P_CONTENTS], b = kHelpStart[P_CONTENTS + 1];
    Line l;
    uint16_t o = readLine(rd, a, l);
    TEST_ASSERT_EQUAL(K_TITLE, l.kind);                              // "Mục lục"
    o = readLine(rd, o, l);
    TEST_ASSERT_EQUAL(K_LINK, l.kind);
    TEST_ASSERT_EQUAL(P_INPUT, l.target);
    // Mục lục: the title + 11 links (FreeCell = page 10, whose byte must not end the line).
    TEST_ASSERT_EQUAL(20 + 11 * 15, pageHeight(rd, a, b));
    TEST_ASSERT_EQUAL(4 + 185 + 4 - 168, maxScroll(pageHeight(rd, a, b)));   // Mục lục scrolls 25 px
    View v{}; v.page = P_CONTENTS; v.hot = -1;
    // The first link: y 46 + 4 + 20 = 70..84; its text from x 18, 7 px a character.
    uint8_t target = 0xFF;
    TEST_ASSERT_EQUAL(1, linkAt(rd, a, b, 0, 30, 75, target));
    TEST_ASSERT_EQUAL(P_INPUT, target);
    TEST_ASSERT_EQUAL(-1, linkAt(rd, a, b, 0, 215, 75, target));      // past its text
    TEST_ASSERT_EQUAL(-1, linkAt(rd, a, b, 0, 30, 55, target));       // the title
    Hit h = hitAt(rd, a, b, v, pageHeight(rd, a, b), 30, 75);
    TEST_ASSERT_EQUAL(HIT_LINK, h.kind);
    TEST_ASSERT_EQUAL(HIT_NONE, hitAt(rd, a, b, v, 185, 30, 30).kind);  // Quay lại: no history
    TEST_ASSERT_EQUAL(HIT_CONTENTS, hitAt(rd, a, b, v, 185, 140, 30).kind);
    v = go(v, P_MINES);
    TEST_ASSERT_EQUAL(P_MINES, v.page);
    TEST_ASSERT_EQUAL(HIT_BACK, hitAt(rd, a, b, v, 185, 30, 30).kind);
    v = scrollBy(v, 13, 400);
    TEST_ASSERT_EQUAL(13, v.scroll);
    v = scrollBy(v, 1000, 400);
    TEST_ASSERT_EQUAL(maxScroll(400), v.scroll);
    v = goBack(v);
    TEST_ASSERT_EQUAL(P_CONTENTS, v.page);
    TEST_ASSERT_EQUAL(0, v.scroll);
    TEST_ASSERT_EQUAL(1, v.nFwd);
    TEST_ASSERT_EQUAL(P_MINES, goForward(v).page);
    // Every link of every page points at a page.
    for (int p = 0; p < kHelpPages; p++)
        for (uint16_t q = kHelpStart[p]; q < kHelpStart[p + 1];) {
            q = readLine(rd, q, l);
            if (l.kind == K_LINK) TEST_ASSERT_TRUE(l.target < kHelpPages);
        }
    // The scroll bar: a page longer than the view → a thumb shorter than the track.
    TEST_ASSERT_TRUE(thumb(400, 0).h < 168 - 32);
    TEST_ASSERT_EQUAL(46 + 16, thumb(400, 0).y);
}

// P-2026-11-29.39 XP-Prop: the Thuộc tính window, Hiện đồng hồ (the tray), Đặt làm hình nền in Display Properties.
void test_props() {
    using namespace Props;
    char b[40];
    sizeLong(32768, b, sizeof(b));    TEST_ASSERT_EQUAL_STRING("32 KB (32.768 byte)", b);
    sizeLong(1234567, b, sizeof(b));  TEST_ASSERT_EQUAL_STRING("1206 KB (1.234.567 byte)", b);
    sizeLong(512, b, sizeof(b));      TEST_ASSERT_EQUAL_STRING("1 KB (512 byte)", b);
    deletedLong(1, 5, 5, 13 * 60 + 40, 29, 11, b, sizeof(b));  TEST_ASSERT_EQUAL_STRING("Hôm nay, 13:40", b);
    deletedLong(1, 4, 5, 9 * 60 + 5, 28, 11, b, sizeof(b));    TEST_ASSERT_EQUAL_STRING("28/11, 09:05", b);
    deletedLong(0, 0, 0, 0, 1, 1, b, sizeof(b));                TEST_ASSERT_EQUAL_STRING("--", b);
    binText(2, 61 * 1024, b, sizeof(b));                        TEST_ASSERT_EQUAL_STRING("2 mục · 61 KB", b);
    // Buttons: OK / Hủy always, Áp dụng only with a change; Thêm / gỡ... on a program; ☐ Hiện đồng hồ on the taskbar.
    View p = photo(2);
    TEST_ASSERT_EQUAL(HIT_OK, hitAt(p, true, 60, 195));
    TEST_ASSERT_EQUAL(HIT_CANCEL, hitAt(p, true, 120, 195));
    TEST_ASSERT_EQUAL(HIT_NONE, hitAt(p, true, 180, 195));           // Áp dụng: nothing changed
    TEST_ASSERT_EQUAL(HIT_NONE, hitAt(p, true, 150, 160));
    TEST_ASSERT_EQUAL(HIT_ADDREMOVE, hitAt(program(XPCore::PROG_CLAUDE), true, 150, 160));
    View t = taskbar(true);
    TEST_ASSERT_FALSE(dirty(t, true));
    TEST_ASSERT_EQUAL(HIT_CLOCK, hitAt(t, true, 60, 165));          // the box or its label
    t.clock = false;
    TEST_ASSERT_TRUE(dirty(t, true));
    TEST_ASSERT_EQUAL(HIT_APPLY, hitAt(t, true, 180, 195));
    TEST_ASSERT_FALSE(dirty(p, false));                              // only the taskbar changes anything
    // Hiện đồng hồ off: the tray loses the clock (43 px), the window buttons keep their place.
    TEST_ASSERT_EQUAL(196, XPCore::trayX(false));
    XPCore::trayClock() = false;
    TEST_ASSERT_EQUAL(219, XPCore::trayX(true));
    TEST_ASSERT_EQUAL(223, XPCore::trayIconX(true));
    TEST_ASSERT_EQUAL(236, XPCore::trayX(false));
    TEST_ASSERT_EQUAL(3, XPCore::slotsFor(true));
    InputCore::Scene s;
    s.bar.trayWeather = true;
    TEST_ASSERT_EQUAL(InputCore::ACT_OPEN, InputCore::leftClick(s, 225, 225, false).kind);   // the weather icon
    TEST_ASSERT_EQUAL(XPCore::PROG_WEATHER, InputCore::leftClick(s, 225, 225, false).prog);
    TEST_ASSERT_NOT_EQUAL(XPCore::PROG_CLOCK, InputCore::leftClick(s, 239, 225, false).prog);   // no clock to open
    XPCore::trayClock() = true;
    TEST_ASSERT_EQUAL(XPCore::PROG_CLOCK, InputCore::leftClick(s, 220, 225, false).prog);
    // Menus: Thuộc tính of an icon / Thùng rác / the taskbar → the window with that object.
    s.menu = XPCore::MENU_ICON_PROG;
    s.menuProg = XPCore::PROG_CODEX;
    s.menuX = 40; s.menuY = 40;
    InputCore::Action a = InputCore::leftClick(s, 60, 40 + 2 + 4 * 17 + 2 * 7 + 8, false);
    TEST_ASSERT_EQUAL(InputCore::ACT_PROPS, a.kind);
    TEST_ASSERT_EQUAL(K_PROGRAM, a.arg);
    TEST_ASSERT_EQUAL(XPCore::PROG_CODEX, a.prog);
    s.menu = XPCore::MENU_TASKBAR;
    s.menuX = 70; s.menuY = 40;
    a = InputCore::leftClick(s, 100, 40 + 2 + 7 * 17 + 3 * 7 + 8, false);
    TEST_ASSERT_EQUAL(InputCore::ACT_PROPS, a.kind);
    TEST_ASSERT_EQUAL(K_TASKBAR, a.arg);
    // Display Properties › Màn nền: with a photo in the middle saved, row 3 = "<tệp> (giữa)" (mode 3).
    TEST_ASSERT_EQUAL(3, DisplayCore::wallRows(false, true));
    TEST_ASSERT_EQUAL(3, DisplayCore::wallOfRow(2, true));
    TEST_ASSERT_EQUAL(2, DisplayCore::wallOfRow(2, false));
    TEST_ASSERT_EQUAL(2, DisplayCore::rowOfWall(3));
    DisplayCore::View dv;
    DisplayCore::Saved sv{3, 0, 80, true, true};
    TEST_ASSERT_EQUAL(3, DisplayCore::hitAt(dv, sv, false, 120, 63 + 2 * 16 + 4).value);
    TEST_ASSERT_EQUAL(1, DisplayCore::hitAt(dv, sv, false, 120, 63 + 16 + 4).value);
    // P-2026-11-29.40 XP-CtxMore: Sắp xếp biểu tượng ▸ (sub-menu against the right edge), the icons by name / hidden,
    // Khởi chạy nhanh (buttons from x 99, one slot less, its Hiện màn nền).
    {
    using namespace InputCore;
    Drop::Ctx c{};
    c.deskIcons = true;
    const Drop::Built par = Drop::ctxParent(4, 30, 166);
    const Drop::Built ar = Drop::build(Drop::M_DESK_ARRANGE, c, &par);
    TEST_ASSERT_EQUAL(106, ar.x); TEST_ASSERT_EQUAL(30, ar.y); TEST_ASSERT_EQUAL(137, ar.h);
    TEST_ASSERT_TRUE(ar.flags[Drop::rowOf(ar, 6)] & Drop::CHECK);      // ✓ Hiện biểu tượng
    // L-14: a desktop menu low on the screen → its sub-menu moves up, bottom ≤ 213 (it went over the taskbar).
    const Drop::Built low = Drop::ctxParent(74, 87, 166);
    const Drop::Built arLow = Drop::build(Drop::M_DESK_ARRANGE, c, &low);
    TEST_ASSERT_EQUAL(214 - 137, arLow.y);
    TEST_ASSERT_TRUE(arLow.y + arLow.h <= 214);
    const Drop::Built par2 = Drop::ctxParent(62, 35, 177);
    TEST_ASSERT_EQUAL(2, Drop::build(Drop::M_BAR_TOOLBARS, c, &par2).x);
    Scene d = deskScene("agent,weather,clock");
    d.menu = XPCore::MENU_DESKTOP;
    d.menuX = 4; d.menuY = 30;
    d.dropSub = Drop::M_DESK_ARRANGE;
    d.dropCtx = c;
    Action a = leftClick(d, 150, 30 + 2 + 8, false);                    // Tên (in the sub-menu, over its parent)
    TEST_ASSERT_EQUAL(ACT_DROP, a.kind);
    TEST_ASSERT_EQUAL(Drop::L_SORT_NAME, a.arg);
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(d, 150, 30 + 2 + 17 + 8, false).kind);   // Kích thước: dim
    d.fitem = 0;
    TEST_ASSERT_EQUAL(ACT_DROP_HOVER, keyAction(d, KEY_LEFT, 0, false).kind);        // ← closes it
    TEST_ASSERT_EQUAL(Drop::M_NONE, keyAction(d, KEY_LEFT, 0, false).x);
    XPCore::DeskIcon ic[XPCore::kDeskMax];
    XPCore::deskByName() = true;   // P-2026-11-29.44: Tên sorts only the shortcuts — the system icons stay first (XP)
    TEST_ASSERT_EQUAL(6, XPCore::deskIcons("agent,photo,fun", ic));
    TEST_ASSERT_EQUAL(XPCore::kDeskDocs, ic[0].prog);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLAUDE, ic[3].prog);                  // Claude · Codex
    TEST_ASSERT_EQUAL(XPCore::PROG_CODEX, ic[4].prog);
    XPCore::deskByName() = false;
    TEST_ASSERT_EQUAL(XPCore::kDeskDocs, (XPCore::deskIcons("agent,photo,fun", ic), ic[0].prog));
    XPCore::deskShow() = false;
    TEST_ASSERT_EQUAL(0, XPCore::deskIcons("agent,photo,fun", ic));      // the trash too (XP)
    XPCore::deskShow() = true;
    XPCore::quickLaunch() = true;
    TEST_ASSERT_EQUAL(99, XPCore::buttonX(0));
    TEST_ASSERT_EQUAL(2, XPCore::slotsFor(true));
    TEST_ASSERT_EQUAL(3, XPCore::slotsFor(false));
    Scene q = deskScene("agent,weather,clock");
    TEST_ASSERT_EQUAL(ACT_SHOW_DESKTOP, leftClick(q, 80, 225, false).kind);
    TEST_ASSERT_EQUAL(PointerCore::kHotQuick, PointerCore::hotAt(q.bar, false, 80, 225));
    XPCore::quickLaunch() = false;
    TEST_ASSERT_EQUAL(71, XPCore::buttonX(0));
    }
}

// P-2026-11-29.37 XP-Drop: every menu bar's drop-downs — place, rows, the window's state, mouse and keys.
void test_drop_menus() {
    using namespace Drop;
    Ctx c{};
    // Explorer: Tệp (2, 39, 95×103), Công cụ / Trợ giúp kept right ≤ 236 (78, 85).
    Built f = build(M_EX_FILE, c);
    TEST_ASSERT_EQUAL(2, f.x); TEST_ASSERT_EQUAL(95, f.w); TEST_ASSERT_EQUAL(103, f.h);
    TEST_ASSERT_EQUAL(5, items(f));
    TEST_ASSERT_FALSE(usable(f, 0));                                 // Mở: nothing chosen
    TEST_ASSERT_TRUE(usable(f, 4));                                  // Đóng
    TEST_ASSERT_EQUAL(78, build(M_EX_TOOLS, c).x);
    TEST_ASSERT_EQUAL(85, build(M_EX_HELP, c).x);
    TEST_ASSERT_EQUAL(60, build(M_EX_VIEW, c).x); TEST_ASSERT_EQUAL(120, build(M_EX_VIEW, c).h);
    c.exPlace = 2; c.exSel = true;                                   // Thùng rác, a row chosen
    f = build(M_EX_FILE, c);
    TEST_ASSERT_EQUAL(L_RESTORE, labelOf(f, 0));
    TEST_ASSERT_TRUE(usable(f, 0));
    TEST_ASSERT_FALSE(usable(f, 3));                                 // Thuộc tính: no window yet
    c.props = true;
    TEST_ASSERT_TRUE(usable(build(M_EX_FILE, c), 3));
    c.exPlace = 1; c.exDetails = true;
    Built v = build(M_EX_VIEW, c);
    TEST_ASSERT_TRUE(v.flags[rowOf(v, 3)] & DOT);                    // • Chi tiết
    TEST_ASSERT_FALSE(v.flags[rowOf(v, 2)] & DOT);
    TEST_ASSERT_TRUE(usable(v, 5));                                  // Làm mới
    TEST_ASSERT_FALSE(usable(v, 0));                                 // Thanh công cụ ▸ (dim)
    // ▾ Quay lại: the places, newest first, at (4, 62, 104).
    c.exNBack = 2; c.exBack[0] = 0; c.exBack[1] = 1;
    Built back = build(M_EX_BACK, c);
    TEST_ASSERT_EQUAL(2, items(back));
    TEST_ASSERT_EQUAL(L_PLACE1, labelOf(back, 0));
    TEST_ASSERT_EQUAL(L_PLACE0, labelOf(back, 1));
    TEST_ASSERT_EQUAL(4, back.x); TEST_ASSERT_EQUAL(62, back.y); TEST_ASSERT_EQUAL(38, back.h);
    TEST_ASSERT_EQUAL(127, build(M_EX_VIEWS, c).x);
    // Trình quản lý tác vụ › Xem: Tốc độ cập nhật ▸ opens left (16, 56, 81×72), • Thường.
    c.tmSpeed = 1;                                                   // Thường
    Built tv = build(M_TM_VIEW, c);
    TEST_ASSERT_EQUAL(94, tv.x);
    TEST_ASSERT_EQUAL(M_TM_SPEED, subOf(tv, 1));
    TEST_ASSERT_EQUAL(M_NONE, subOf(tv, 0));
    Built sp = build(M_TM_SPEED, c, &tv);
    TEST_ASSERT_EQUAL(16, sp.x); TEST_ASSERT_EQUAL(56, sp.y); TEST_ASSERT_EQUAL(72, sp.h);
    TEST_ASSERT_TRUE(sp.flags[1] & DOT);
    TEST_ASSERT_EQUAL(120, build(M_TM_WIN, c).x); TEST_ASSERT_EQUAL(106, build(M_TM_WIN, c).h);
    TEST_ASSERT_FALSE(usable(build(M_TM_WIN, c), 2));                // Thu nhỏ: no task chosen
    TEST_ASSERT_EQUAL(36, build(M_TM_HELP, c).x);
    TEST_ASSERT_EQUAL(29, build(M_CALC_HELP, c).x);
    TEST_ASSERT_FALSE(usable(build(M_CALC_EDIT, c), 1));             // Dán: nothing copied
    TEST_ASSERT_EQUAL(99, build(M_NOTE_VIEW, c).x);
    TEST_ASSERT_EQUAL(144, build(M_MINES_GAME, c).h);
    TEST_ASSERT_EQUAL(66, build(M_MINES_HELP, c).x);
    // Bars: which menu each item opens; ← / → wrap along the bar.
    TEST_ASSERT_EQUAL(M_EX_VIEW, barMenuAt(XPCore::PROG_EXPLORER, 70, 30));
    TEST_ASSERT_EQUAL(M_NOTE_FORMAT, barMenuAt(XPCore::PROG_NOTE, 70, 30));
    TEST_ASSERT_EQUAL(M_NONE, barMenuAt(XPCore::PROG_CLOCK, 10, 30));
    TEST_ASSERT_EQUAL(M_EX_FILE, nextBarMenu(M_EX_HELP, 1));
    TEST_ASSERT_EQUAL(M_TM_HELP, nextBarMenu(M_TM_FILE, -1));
    TEST_ASSERT_EQUAL(M_NONE, nextBarMenu(M_EX_BACK, 1));
    TEST_ASSERT_EQUAL(1, step(f, 0, 1));
    TEST_ASSERT_EQUAL(4, step(f, 0, -1));
    // Input: a bar click opens; with it open, another bar item switches, its own closes, outside closes.
    using namespace InputCore;
    Scene s;
    s.caption = true;
    s.shown = XPCore::PROG_EXPLORER;
    Action a = leftClick(s, 70, 30, false);
    TEST_ASSERT_EQUAL(ACT_DROP_OPEN, a.kind);
    TEST_ASSERT_EQUAL(M_EX_VIEW, a.arg);
    s.modal = true;                                                  // a box up: the bar does nothing
    TEST_ASSERT_NOT_EQUAL(ACT_DROP_OPEN, leftClick(s, 70, 30, false).kind);
    s.modal = false;
    s.menu = XPCore::MENU_DROP;
    s.drop = M_EX_VIEW;
    s.dropCtx = c;
    TEST_ASSERT_EQUAL(ACT_DROP_OPEN, leftClick(s, 10, 30, false).kind);
    TEST_ASSERT_EQUAL(ACT_MENU_CLOSE, leftClick(s, 70, 30, false).kind);
    TEST_ASSERT_EQUAL(ACT_MENU_CLOSE, leftClick(s, 220, 180, false).kind);
    a = leftClick(s, 80, 39 + 2 + 3 * 17 + 7 + 8, false);            // Chi tiết
    TEST_ASSERT_EQUAL(ACT_DROP, a.kind);
    TEST_ASSERT_EQUAL(L_DETAILS, a.arg);
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(s, 80, 39 + 2 + 8, false).kind);   // Thanh công cụ: dim
    // Keys: ↓ walks, → the next bar menu, Enter chooses, Esc closes.
    s.hover = -1;
    a = keyAction(s, KEY_DOWN, 0, false);
    TEST_ASSERT_EQUAL(ACT_DROP_HOVER, a.kind);
    TEST_ASSERT_EQUAL(0, a.arg);
    a = keyAction(s, KEY_RIGHT, 0, false);
    TEST_ASSERT_EQUAL(ACT_DROP_OPEN, a.kind);
    TEST_ASSERT_EQUAL(M_EX_TOOLS, a.arg);
    s.hover = 3;
    TEST_ASSERT_EQUAL(L_DETAILS, keyAction(s, KEY_ENTER, 0, false).arg);
    TEST_ASSERT_EQUAL(ACT_MENU_CLOSE, keyAction(s, KEY_ESC, 0, false).kind);
    // Trình quản lý tác vụ › Xem › Tốc độ ▸: → opens the sub-menu, its item chosen, Esc closes only it.
    Scene t;
    t.menu = XPCore::MENU_DROP;
    t.drop = M_TM_VIEW;
    t.dropCtx = c;
    t.hover = 1;
    a = keyAction(t, KEY_RIGHT, 0, false);
    TEST_ASSERT_EQUAL(ACT_DROP_HOVER, a.kind);
    TEST_ASSERT_EQUAL(M_TM_SPEED, a.x);
    TEST_ASSERT_EQUAL(0, a.y);
    t.dropSub = M_TM_SPEED;
    t.fitem = 2;
    TEST_ASSERT_EQUAL(L_LOW, keyAction(t, KEY_ENTER, 0, false).arg);
    a = leftClick(t, 30, 56 + 2 + 8, false);
    TEST_ASSERT_EQUAL(L_HIGH, a.arg);
    TEST_ASSERT_EQUAL(XPCore::PROG_TASKMGR, a.prog);
    a = keyAction(t, KEY_ESC, 0, false);
    TEST_ASSERT_EQUAL(ACT_DROP_HOVER, a.kind);
    TEST_ASSERT_EQUAL(M_NONE, a.x);
    // Máy tính bỏ túi › Sửa › Chép / Dán, Xem › Nhóm chữ số (XP-Calc-MenuEdit / -MenuView).
    CalcCore::State k;
    CalcCore::press(k, 1); CalcCore::press(k, 1 + 6); CalcCore::press(k, 1 + 12);   // 7 4 1
    CalcCore::copy(k);
    TEST_ASSERT_TRUE(k.hasClip);
    CalcCore::press(k, CalcCore::KEY_C);
    TEST_ASSERT_TRUE(k.hasClip);                                     // C keeps the clipboard
    CalcCore::paste(k);
    TEST_ASSERT_EQUAL_STRING("741.", CalcCore::viewOf(k, -1).display);
    k.group = true;
    CalcCore::press(k, 2); CalcCore::press(k, 3);                    // 8 9 → 74189
    TEST_ASSERT_EQUAL_STRING("74,189.", CalcCore::viewOf(k, -1).display);
    char g[24];
    CalcCore::groupDigits("-1234567.5", g); TEST_ASSERT_EQUAL_STRING("-1,234,567.5", g);
    CalcCore::groupDigits("12.", g);        TEST_ASSERT_EQUAL_STRING("12.", g);
    // Dò mìn under its menu bar (XP-Mines-Bar): 15-px cells from (52, 75), the face at (107, 43).
    TEST_ASSERT_EQUAL(0, Mines::cellAt(52, 75));
    TEST_ASSERT_EQUAL(1, Mines::cellAt(67, 75));
    TEST_ASSERT_EQUAL(80, Mines::cellAt(52 + 15 * 8 + 14, 75 + 15 * 8 + 14));
    TEST_ASSERT_EQUAL(-1, Mines::cellAt(52 + 15 * 9, 80));
    TEST_ASSERT_TRUE(Mines::faceAt(110, 50));
    TEST_ASSERT_FALSE(Mines::faceAt(110, 35));
    TEST_ASSERT_EQUAL(M_MINES_GAME, barMenuAt(XPCore::PROG_MINES, 20, 30));
    // P-2026-11-29.38: Trợ giúp › Giới thiệu lit; the About box is modal over its window — only OK / ×, Enter / Esc.
    c.about = true;
    TEST_ASSERT_TRUE(usable(build(M_CALC_HELP, c), 1));
    Scene ab;
    ab.caption = true;
    ab.shown = XPCore::PROG_CALC;
    ab.about = true;
    ab.modal = true;
    TEST_ASSERT_EQUAL(ACT_ABOUT_CLOSE, leftClick(ab, 190, 195, false).kind);   // OK
    TEST_ASSERT_EQUAL(ACT_ABOUT_CLOSE, leftClick(ab, 220, 35, false).kind);    // ×
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(ab, 50, 120, false).kind);           // the window under it
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(ab, 10, 30, false).kind);            // its menu bar too
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(ab, 226, 10, false).kind);           // its ×: the box first (XP)
    TEST_ASSERT_EQUAL(ACT_START, leftClick(ab, 20, 225, false).kind);          // the taskbar still works
    TEST_ASSERT_EQUAL(ACT_ABOUT_CLOSE, keyAction(ab, KEY_ENTER, 0, false).kind);
    TEST_ASSERT_EQUAL(ACT_ABOUT_CLOSE, keyAction(ab, KEY_ESC, 0, false).kind);
    TEST_ASSERT_EQUAL(ACT_ALTTAB, keyAction(ab, KEY_TAB, MOD_ALT, false).kind);
    TEST_ASSERT_EQUAL(ACT_NONE, keyAction(ab, KEY_DOWN, 0, false).kind);
}

// P-2026-11-29.36 XP-Photo-Viewer / -Slideshow: the window's buttons, the slide show's bar and keys.
void test_photo_viewer() {
    using namespace PhotoView;
    TEST_ASSERT_EQUAL(B_PREV, viewerButton(75, 200));
    TEST_ASSERT_EQUAL(B_NEXT, viewerButton(100, 200));
    TEST_ASSERT_EQUAL(B_SHOW, viewerButton(130, 200));
    TEST_ASSERT_EQUAL(B_DEL, viewerButton(160, 200));
    TEST_ASSERT_EQUAL(B_NONE, viewerButton(120, 200));                // the separator
    TEST_ASSERT_EQUAL(B_NONE, viewerButton(100, 150));                // the photo
    TEST_ASSERT_EQUAL(S_PREV, showButton(130, 10));
    TEST_ASSERT_EQUAL(S_CLOSE, showButton(230, 20));
    TEST_ASSERT_EQUAL(S_NONE, showButton(100, 10));
    InputCore::Scene s;
    s.slideshow = true;
    InputCore::Action a = InputCore::leftClick(s, 150, 10, false);
    TEST_ASSERT_EQUAL(InputCore::ACT_SLIDE, a.kind);
    TEST_ASSERT_EQUAL(S_PAUSE, a.arg);
    TEST_ASSERT_EQUAL(S_NEXT, InputCore::leftClick(s, 100, 120, false).arg);   // a click on the photo: the next
    TEST_ASSERT_EQUAL(S_CLOSE, InputCore::keyAction(s, InputCore::KEY_ESC, 0, false).arg);
    TEST_ASSERT_EQUAL(S_PREV, InputCore::keyAction(s, InputCore::KEY_LEFT, 0, false).arg);
    TEST_ASSERT_TRUE(InputCore::deviceWindow(XPCore::PROG_PHOTO));
}

// P-2026-11-29.36 XP-LogOff / XP-Welcome: the Log Off box, the welcome screen.
void test_logoff_logon() {
    using namespace InputCore;
    Scene s;
    s.menu = XPCore::MENU_LOGOFF;
    TEST_ASSERT_EQUAL(ACT_LOGOFF, leftClick(s, 160, 100, false).kind);        // Đăng xuất
    TEST_ASSERT_EQUAL(ACT_LOGOFF, leftClick(s, 60, 100, false).kind);         // Chuyển (one user)
    TEST_ASSERT_EQUAL(ACT_MENU_CLOSE, leftClick(s, 170, 140, false).kind);    // Hủy
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(s, 10, 10, false).kind);            // modal
    TEST_ASSERT_EQUAL(ACT_LOGOFF, keyAction(s, KEY_ENTER, 0, false).kind);
    TEST_ASSERT_EQUAL(ACT_MENU_CLOSE, keyAction(s, KEY_ESC, 0, false).kind);
    TEST_ASSERT_EQUAL(CursorCore::SHAPE_HAND, shapeAt(s, 170, 140));
    Scene w;
    w.logon = true;
    TEST_ASSERT_EQUAL(ACT_LOGON, leftClick(w, 180, 110, false).kind);        // the user tile
    TEST_ASSERT_EQUAL(ACT_TURNOFF_BOX, leftClick(w, 40, 225, false).kind);   // Tắt máy tính
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(w, 40, 60, false).kind);
    TEST_ASSERT_EQUAL(ACT_LOGON, keyAction(w, KEY_ENTER, 0, false).kind);
    TEST_ASSERT_EQUAL(ACT_NONE, keyAction(w, KEY_WIN, 0, false).kind);       // no Start there
}

// P-2026-11-29.35 Xếp bài: the deal, the rules, XP Standard scoring, the clicks, win / stuck.
static Sol::Game solEmpty() {
    Sol::Game g;
    // everything in the stock, other piles empty
    for (int i = 0; i < 52; i++) g.cards[i] = (uint8_t)i;
    g.start[Sol::P_STOCK] = 0;
    for (int p = Sol::P_WASTE; p <= Sol::P_COUNT; p++) g.start[p] = 52;
    memset(g.down, 0, sizeof(g.down));
    return g;
}
// Move card [c] (wherever it is) onto the end of pile [to].
static void solPut(Sol::Game& g, uint8_t c, int to) {
    for (int p = 0; p < Sol::P_COUNT; p++)
        for (int i = 0; i < Sol::size(g, p); i++)
            if (Sol::at(g, p, i) == c) {
                // bring it to the top of its pile, then move one
                const int n = Sol::size(g, p);
                for (int k = i; k < n - 1; k++) {
                    uint8_t& a = g.cards[g.start[p] + k];
                    uint8_t& b = g.cards[g.start[p] + k + 1];
                    const uint8_t t = a; a = b; b = t;
                }
                Sol::moveRun(g, p, 1, to);
                return;
            }
}
static int solCX(int k) { return Sol::colX(k) + 10; }

void test_sol_deal_and_rules() {
    using namespace Sol;
    Game g;
    int seed = 7;
    deal(g, [&seed](int n) { seed = seed * 1103515245 + 12345; return (int)((unsigned)seed % (unsigned)n); });
    TEST_ASSERT_EQUAL(24, size(g, P_STOCK));
    for (int c = 0; c < 7; c++) {
        TEST_ASSERT_EQUAL(c + 1, size(g, P_TAB0 + c));
        TEST_ASSERT_EQUAL(c, g.down[c]);
    }
    bool seen[52] = {};
    for (int i = 0; i < 52; i++) seen[g.cards[i]] = true;
    for (int i = 0; i < 52; i++) TEST_ASSERT_TRUE(seen[i]);        // every card once
    // rules: K on an empty column, 7♥ on 8♠, not on 8♦; A then 2 of the same suit on a foundation
    Game e = solEmpty();
    const uint8_t K_S = 12, H7 = 13 + 6, S8 = 7, D8 = 39 + 7, A_C = 26, C2 = 27;
    TEST_ASSERT_TRUE(fits(e, K_S, P_TAB0, 1));
    TEST_ASSERT_FALSE(fits(e, H7, P_TAB0, 1));
    solPut(e, S8, P_TAB0 + 1);
    TEST_ASSERT_TRUE(fits(e, H7, P_TAB0 + 1, 1));
    solPut(e, D8, P_TAB0 + 2);
    TEST_ASSERT_FALSE(fits(e, H7, P_TAB0 + 2, 1));
    TEST_ASSERT_TRUE(fits(e, A_C, P_FOUND0, 1));
    TEST_ASSERT_FALSE(fits(e, C2, P_FOUND0, 1));
    solPut(e, A_C, P_FOUND0);
    TEST_ASSERT_TRUE(fits(e, C2, P_FOUND0, 1));
    TEST_ASSERT_FALSE(fits(e, C2, P_FOUND0, 2));                   // one card at a time
}

void test_sol_clicks_and_score() {
    using namespace Sol;
    Game g = solEmpty();
    // column 0: 8♠ face up; the waste: 7♥ (top); the stock: the rest
    solPut(g, 7, P_TAB0);
    solPut(g, 13 + 6, P_WASTE);
    const int ty = kTopY + 10;
    // click the waste: selected; click column 0: moved (+5)
    TEST_ASSERT_TRUE(click(g, solCX(1), ty, false));
    TEST_ASSERT_EQUAL(P_WASTE, g.selPile);
    TEST_ASSERT_TRUE(click(g, solCX(0), kTabY + 10, false));
    TEST_ASSERT_EQUAL(2, size(g, P_TAB0));
    TEST_ASSERT_EQUAL(5, g.score);
    TEST_ASSERT_EQUAL(-1, g.selPile);
    TEST_ASSERT_TRUE(g.started);
    // an illegal place drops the selection
    click(g, solCX(0), kTabY + 15, false);                         // select 7♥ (the top of column 0)
    TEST_ASSERT_EQUAL(P_TAB0, g.selPile);
    click(g, solCX(5), kTabY + 10, false);                         // empty column: only a K
    TEST_ASSERT_EQUAL(-1, g.selPile);
    TEST_ASSERT_EQUAL(2, size(g, P_TAB0));
    // the stock: one card to the waste; a double click of an A sends it up (+10)
    const int before = size(g, P_STOCK);
    click(g, solCX(0), ty, false);
    TEST_ASSERT_EQUAL(before - 1, size(g, P_STOCK));
    TEST_ASSERT_EQUAL(1, size(g, P_WASTE));
    Game a = solEmpty();
    solPut(a, 0, P_TAB0 + 3);                                       // A♠ alone in column 3
    TEST_ASSERT_TRUE(click(a, solCX(3), kTabY + 5, true));
    TEST_ASSERT_EQUAL(1, size(a, P_FOUND0));
    TEST_ASSERT_EQUAL(10, a.score);
    // a face-down top turns (+5)
    Game d = solEmpty();
    solPut(d, 30, P_TAB0 + 2);
    d.down[2] = 1;
    TEST_ASSERT_TRUE(click(d, solCX(2), kTabY + 5, false));
    TEST_ASSERT_EQUAL(0, d.down[2]);
    TEST_ASSERT_EQUAL(5, d.score);
    // the clock: −2 every 10 s
    a.score = 10;
    for (int i = 0; i < 10; i++) second(a);
    TEST_ASSERT_EQUAL(10, a.secs);
    TEST_ASSERT_EQUAL(8, a.score);
    // recycling the waste: −100, floored at 0
    Game r = solEmpty();
    while (size(r, P_STOCK)) moveRun(r, P_STOCK, 1, P_WASTE);
    r.score = 30;
    click(r, solCX(0), ty, false);
    TEST_ASSERT_EQUAL(52, size(r, P_STOCK));
    TEST_ASSERT_EQUAL(0, r.score);
}

void test_sol_win_stuck_geometry() {
    using namespace Sol;
    Game w = solEmpty();
    for (int s2 = 0; s2 < 4; s2++) for (int k = 0; k < 13; k++) solPut(w, (uint8_t)(s2 * 13 + k), P_FOUND0 + s2);
    TEST_ASSERT_TRUE(won(w));
    settle(w);
    TEST_ASSERT_EQUAL(BOX_WIN, w.box);
    // stuck: 3 kings alone in columns with nothing anywhere else that can move
    Game st = solEmpty();
    while (size(st, P_STOCK)) moveRun(st, P_STOCK, 1, P_TAB0);     // all in column 0, face up from index 0
    st.down[0] = 51;                                               // all face down but the top: a turn is a move
    TEST_ASSERT_TRUE(anyMove(st));
    // geometry: a long column steps less so its bottom stays ≤ 195
    Game c = solEmpty();
    for (int i = 0; i < 6; i++) solPut(c, (uint8_t)(13 + i), P_TAB0 + 6);
    c.down[6] = 6;
    for (int i = 12; i >= 0; i--) solPut(c, (uint8_t)(i), P_TAB0 + 6);
    TEST_ASSERT_TRUE(upStep(c, 6) < 12);
    TEST_ASSERT_TRUE(colBottom(c, 6) <= kBottom);
    const Spot sp = spotAt(c, colX(2) + 5, kTopY + 5);
    TEST_ASSERT_EQUAL(-1, sp.pile);                                // the gap between waste and foundations
}

// P-2026-11-29.35 Ghi chú: word wrap at 30 characters (UTF-8), the scroll bar, the Mở box.
void test_note_wrap_scroll() {
    using namespace NoteCore;
    std::vector<std::string> out;
    auto w = wrap([&out](const char* s2, int n) { out.push_back(std::string(s2, n)); });
    const char* t = "Claude \xC2\xB7 glimmer \xC2\xB7 14:02\n"
                    "Th\xC3\xAAm / g\xE1\xBB\xA1 ch\xC6\xB0\xC6\xA1ng tr\xC3\xACnh, C\xC3\xA0i \xC4\x91\xE1\xBA\xB7t, V\xC3\xB9ng\n\n";
    for (const char* p = t; *p; p++) w.push(*p);
    w.end();
    TEST_ASSERT_EQUAL(4, (int)out.size());
    TEST_ASSERT_EQUAL_STRING("Claude \xC2\xB7 glimmer \xC2\xB7 14:02", out[0].c_str());
    TEST_ASSERT_EQUAL_STRING("Th\xC3\xAAm / g\xE1\xBB\xA1 ch\xC6\xB0\xC6\xA1ng tr\xC3\xACnh, C\xC3\xA0i", out[1].c_str());   // 27 chars
    TEST_ASSERT_EQUAL_STRING("\xC4\x91\xE1\xBA\xB7t, V\xC3\xB9ng", out[2].c_str());
    TEST_ASSERT_EQUAL(0, (int)out[3].size());                      // the blank line between entries
    // a word longer than a line breaks
    out.clear();
    auto w2 = wrap([&out](const char* s2, int n) { out.push_back(std::string(s2, n)); });
    for (int i = 0; i < 35; i++) w2.push('x');
    w2.end();
    TEST_ASSERT_EQUAL(2, (int)out.size());
    TEST_ASSERT_EQUAL(30, (int)out[0].size());
    // scroll bar: short notes fill the track; ▲ / ▼ one line, the track one page
    TEST_ASSERT_EQUAL(kBarH - 32, thumb(10, 0).h);
    TEST_ASSERT_EQUAL(0, maxTop(10));
    TEST_ASSERT_EQUAL(27, maxTop(40));
    TEST_ASSERT_EQUAL(1, scrollClick(230, 205, 0, 40));
    TEST_ASSERT_EQUAL(0, scrollClick(230, 45, 0, 40));
    TEST_ASSERT_EQUAL(13, scrollClick(230, 180, 0, 40));
    TEST_ASSERT_EQUAL(27, clampTop(99, 40));
    // menu bar and the Mở box
    TEST_ASSERT_EQUAL(0, menuAt(10, 30));
    TEST_ASSERT_EQUAL(4, menuAt(170, 30));
    TEST_ASSERT_EQUAL(1, listRowAt(50, 112));
    TEST_ASSERT_EQUAL(2, listTop(4, 8));
    char f[24];
    fileName("my app!", f, sizeof(f));
    TEST_ASSERT_EQUAL_STRING("my_app_", f);
    // Ghi chú's Tệp menu (a drop-down since P-2026-11-29.37): Mở... (item 1), Thoát (item 5)
    Drop::Ctx dc{};
    InputCore::Scene sc;
    sc.menu = XPCore::MENU_DROP;
    sc.drop = Drop::M_NOTE_FILE;
    sc.dropCtx = dc;
    TEST_ASSERT_EQUAL(122, Drop::build(Drop::M_NOTE_FILE, dc).w);
    TEST_ASSERT_EQUAL(120, Drop::build(Drop::M_NOTE_FILE, dc).h);
    TEST_ASSERT_EQUAL(Drop::L_OPENDOTS, InputCore::leftClick(sc, 30, 39 + 2 + 17 + 8, false).arg);
    TEST_ASSERT_EQUAL(InputCore::ACT_NONE, InputCore::leftClick(sc, 30, 39 + 2 + 8, false).kind);   // Mới: dim
    const InputCore::Action ex = InputCore::leftClick(sc, 30, 39 + 2 + 5 * 17 + 2 * 7 + 8, false);
    TEST_ASSERT_EQUAL(Drop::L_EXIT, ex.arg);
    TEST_ASSERT_EQUAL(XPCore::PROG_NOTE, ex.prog);
}

// P-2026-11-29.34: Thêm / gỡ chương trình — rows, the opened row, its button, R-SK-1, the pack toggled.
void test_cpl_addremove() {
    using namespace Cpl;
    const char* on = "agent,photo,weather,clock";
    AddRemove v;
    int8_t r[Skill::kCount];
    TEST_ASSERT_EQUAL(4, rows(on, TAB_INSTALLED, r));
    TEST_ASSERT_EQUAL(1, rows(on, TAB_ADD, r));
    TEST_ASSERT_EQUAL(4, r[0]);                                   // Giải trí not installed
    TEST_ASSERT_EQUAL(44, rowY(on, v, 0));
    TEST_ASSERT_EQUAL(64, rowY(on, v, 1));
    v.sel = 2;                                                    // Thời tiết opened: 20 + 13 + 28 = 61
    TEST_ASSERT_EQUAL(61, rowH(on, v, 2, 2));
    TEST_ASSERT_EQUAL(147, rowY(on, v, 3));                       // the next row 2 below
    const Rect b = rowButton(on, v);
    TEST_ASSERT_EQUAL(178, b.x);
    TEST_ASSERT_EQUAL(120, b.y);
    TEST_ASSERT_EQUAL(HIT_BUTTON, hitAddRemove(on, v, 200, 125).kind);
    TEST_ASSERT_EQUAL(HIT_ROW, hitAddRemove(on, v, 100, 150).kind);
    TEST_ASSERT_EQUAL(3, hitAddRemove(on, v, 100, 150).value);
    TEST_ASSERT_EQUAL(-1, hitAddRemove(on, v, 100, 200).value);   // blank: drop the selection
    TEST_ASSERT_EQUAL(1, hitAddRemove(on, v, 20, 100).value);     // Thêm
    v.confirm = true;
    TEST_ASSERT_EQUAL(HIT_YES, hitAddRemove(on, v, 70, 150).kind);
    TEST_ASSERT_EQUAL(HIT_NO, hitAddRemove(on, v, 150, 150).kind);
    // R-SK-1: the last pack — Gỡ dim, the 2-line note: 20 + 13·4 + 28 = 100.
    AddRemove last;
    last.sel = 0;
    TEST_ASSERT_TRUE(lastOne("agent", TAB_INSTALLED));
    TEST_ASSERT_EQUAL(100, rowH("agent", last, 0, 0));
    TEST_ASSERT_EQUAL(HIT_NONE, hitAddRemove("agent", last, 200, 44 + 100 - 20).kind);
    char out[48];
    toggled(on, 2, false, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("agent,photo,clock", out);
    toggled(out, 4, true, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("agent,photo,clock,fun", out);
    toggled("agent", 0, false, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("", out);                            // the caller refuses it
}

// P-2026-11-29.34: Cài đặt's grid, Vùng's choice, Thẻ agent's boxes, OK / Hủy / Áp dụng.
void test_cpl_dialogs() {
    using namespace Cpl;
    TEST_ASSERT_EQUAL(IT_DISPLAY, hitControl(40, 50).value);
    TEST_ASSERT_EQUAL(IT_ADDREMOVE, hitControl(200, 60).value);
    TEST_ASSERT_EQUAL(IT_CARDS, hitControl(120, 130).value);
    TEST_ASSERT_EQUAL(-1, hitControl(200, 140).value);            // the empty 6th cell
    TEST_ASSERT_EQUAL(IT_CARDS, moveControl(IT_ADDREMOVE, 0, 1)); // ↓ from Thêm / gỡ: no cell → the last one
    TEST_ASSERT_EQUAL(IT_CLOCK, moveControl(IT_DISPLAY, 1, 0));
    Saved s{true, true, true, false};
    Region rg;
    TEST_ASSERT_FALSE(dirtyRegion(rg, s));
    TEST_ASSERT_EQUAL(HIT_NONE, hitRegion(rg, s, 180, 195).kind); // Áp dụng dim
    const Hit h = hitRegion(rg, s, 60, 78);
    TEST_ASSERT_EQUAL(HIT_RADIO, h.kind);
    TEST_ASSERT_EQUAL(0, h.value);                                // 12 giờ
    rg.h24 = 0;
    TEST_ASSERT_TRUE(dirtyRegion(rg, s));
    TEST_ASSERT_EQUAL(HIT_APPLY, hitRegion(rg, s, 180, 195).kind);
    TEST_ASSERT_EQUAL(HIT_OK, hitRegion(rg, s, 60, 195).kind);
    Cards c;
    TEST_ASSERT_EQUAL(2, hitCards(c, s, 30, 133).value);          // Ban đêm
    c = toggleCard(c, s, 2);
    TEST_ASSERT_TRUE(shownNight(c, s));
    TEST_ASSERT_TRUE(dirtyCards(c, s));
    c = toggleCard(c, s, 2);
    TEST_ASSERT_FALSE(dirtyCards(c, s));
    TEST_ASSERT_EQUAL(2, hotButton(180, 195, true));
    TEST_ASSERT_EQUAL(-1, hotButton(180, 195, false));
}

// P-2026-11-29.34 XP-Menu-Icon: a program icon / the Recycle Bin.
void test_icon_menus() {
    using namespace InputCore;
    TEST_ASSERT_EQUAL(112, XPCore::menuW(XPCore::MENU_ICON_PROG));
    TEST_ASSERT_EQUAL(103, XPCore::menuH(XPCore::MENU_ICON_PROG));
    TEST_ASSERT_EQUAL(152, XPCore::menuW(XPCore::MENU_ICON_TRASH));
    TEST_ASSERT_EQUAL(62, XPCore::menuH(XPCore::MENU_ICON_TRASH));
    Scene s;
    s.menu = XPCore::MENU_ICON_PROG;
    s.menuX = 40; s.menuY = 30; s.menuProg = XPCore::PROG_CLAUDE;
    Action a = leftClick(s, 60, 30 + 2 + 8, false);               // Mở
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLAUDE, a.prog);
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(s, 60, 30 + 2 + 17 + 7 + 8, false).kind);   // Tạo lối tắt: dim
    s.menu = XPCore::MENU_ICON_TRASH;
    s.menuProg = XPCore::kDeskTrash;
    a = leftClick(s, 60, 30 + 2 + 8, false);
    TEST_ASSERT_EQUAL(XPCore::PROG_EXPLORER, a.prog);
    TEST_ASSERT_EQUAL(kPlaceTrash, a.arg);
    s.menuMin = false;                                            // the bin has something
    TEST_ASSERT_EQUAL(ACT_EMPTY_TRASH, leftClick(s, 60, 30 + 2 + 17 + 8, false).kind);
    s.menuMin = true;                                             // empty: Dọn sạch dims
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(s, 60, 30 + 2 + 17 + 8, false).kind);
    // A right click on the bin: its menu, Dọn sạch dim when empty.
    Scene d;
    d.desktop = true;
    d.nIcons = 1;
    d.icons[0].prog = XPCore::kDeskTrash; d.icons[0].cx = 40; d.icons[0].y = 10;
    d.trashEmpty = true;
    a = rightClick(d, 40, 20, 0);
    TEST_ASSERT_EQUAL(XPCore::MENU_ICON_TRASH, a.arg);
    TEST_ASSERT_TRUE(a.min);
}

// P-2026-11-29 (XP): keys walk into Start › All Programs and its folders; ← / Esc close one level.
void test_start_keys() {
    using namespace InputCore;
    using namespace PointerCore;
    Scene s;
    s.menu = XPCore::MENU_START;
    startLayout(startIn("agent,fun"), s.start);
    const int allRow = startIndexOf(s.start, S_ALL);
    s.hover = allRow;
    Action a = keyAction(s, KEY_RIGHT, 0, false);                 // → on Tất cả chương trình
    TEST_ASSERT_EQUAL(ACT_START_NAV, a.kind);
    TEST_ASSERT_TRUE(a.min);
    TEST_ASSERT_EQUAL(0, a.arg);
    TEST_ASSERT_EQUAL(F_NONE, a.x);
    TEST_ASSERT_EQUAL(ACT_START_NAV, keyAction(s, KEY_ENTER, 0, false).kind);
    s.all = true;
    s.sub = 0;                                                    // Phụ kiện
    TEST_ASSERT_EQUAL(1, keyAction(s, KEY_DOWN, 0, false).arg);
    TEST_ASSERT_EQUAL(s.start.subN - 1, keyAction(s, KEY_UP, 0, false).arg);   // wraps
    a = keyAction(s, KEY_RIGHT, 0, false);                        // opens the folder, its item lit
    TEST_ASSERT_EQUAL(F_ACCESSORIES, a.x);
    TEST_ASSERT_EQUAL(0, a.y);
    s.sub = 2;                                                    // Claude
    a = keyAction(s, KEY_ENTER, 0, false);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLAUDE, a.prog);
    TEST_ASSERT_EQUAL(ACT_NONE, keyAction(s, KEY_RIGHT, 0, false).kind);   // a program has no sub-menu
    a = keyAction(s, KEY_ESC, 0, false);                          // Esc: All Programs closes, Start stays
    TEST_ASSERT_EQUAL(ACT_START_NAV, a.kind);
    TEST_ASSERT_FALSE(a.min);
    TEST_ASSERT_EQUAL(allRow, a.prog);
    // In a folder: Enter opens its program, ← / Esc close only the folder.
    s.sub = 1;
    s.folder = F_GAMES;
    a = keyAction(s, KEY_ENTER, 0, false);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_MINES, a.prog);
    a = keyAction(s, KEY_ESC, 0, false);
    TEST_ASSERT_EQUAL(ACT_START_NAV, a.kind);
    TEST_ASSERT_TRUE(a.min);
    TEST_ASSERT_EQUAL(F_NONE, a.x);
    TEST_ASSERT_EQUAL(1, a.arg);                                  // the folder row stays lit
    // The left column: Esc still closes Start.
    s.all = false;
    s.folder = F_NONE;
    TEST_ASSERT_EQUAL(ACT_MENU_CLOSE, keyAction(s, KEY_ESC, 0, false).kind);
}

// App design 2026-11-29.15: Shift+Tab = Tab backwards; with the Alt+Tab box up, one tile back.
void test_shift_tab() {
    using namespace InputCore;
    Scene s;
    Action a = keyAction(s, KEY_TAB, MOD_SHIFT, true);
    TEST_ASSERT_EQUAL(ACT_ALTTAB, a.kind);
    TEST_ASSERT_EQUAL(-1, a.arg);
    s.menu = XPCore::MENU_DESKTOP;
    s.hover = 5;
    TEST_ASSERT_EQUAL(1, keyAction(s, KEY_TAB, MOD_SHIFT, false).arg);      // Thuộc tính → Làm mới (dim skipped)
    s.hover = 1;
    TEST_ASSERT_EQUAL(5, keyAction(s, KEY_TAB, 0, false).arg);              // Tab: down
    s.menu = XPCore::MENU_TURNOFF;
    s.hover = 1;
    TEST_ASSERT_EQUAL(0, keyAction(s, KEY_TAB, MOD_SHIFT, false).arg);      // Tắt → Chờ
    s.menu = XPCore::MENU_START;
    PointerCore::startLayout(startIn("agent"), s.start);
    s.hover = 2;
    TEST_ASSERT_EQUAL(1, keyAction(s, KEY_TAB, MOD_SHIFT, false).arg);
}

// P-2026-11-29.33 XP-Menu-File: right click on a file in Explorer; the photo / Thùng rác menus.
void test_file_menus() {
    using namespace InputCore;
    TEST_ASSERT_EQUAL(142, XPCore::menuW(XPCore::MENU_FILE_PHOTO));
    TEST_ASSERT_EQUAL(86, XPCore::menuH(XPCore::MENU_FILE_PHOTO));
    TEST_ASSERT_EQUAL(112, XPCore::menuW(XPCore::MENU_FILE_TRASH));
    TEST_ASSERT_EQUAL(93, XPCore::menuH(XPCore::MENU_FILE_TRASH));
    TEST_ASSERT_TRUE(XPCore::contextMenu(XPCore::MENU_FILE_TRASH));
    // Top-left at the click, moved in: right ≤ 236, bottom ≤ 195.
    int x = 200, y = 150;
    XPCore::menuClamp(XPCore::MENU_FILE_PHOTO, x, y);
    TEST_ASSERT_EQUAL(237 - 142, x);
    TEST_ASSERT_EQUAL(196 - 86, y);
    x = 70; y = 80;
    XPCore::menuClamp(XPCore::MENU_FILE_TRASH, x, y);
    TEST_ASSERT_EQUAL(70, x);
    TEST_ASSERT_EQUAL(80, y);
    // A right click inside Explorer goes to its channel (it picks the file, selects it, opens the menu).
    Scene s;
    s.shown = XPCore::PROG_EXPLORER;
    s.caption = true;
    Action a = rightClick(s, 40, 60, 0);
    TEST_ASSERT_EQUAL(ACT_INSIDE, a.kind);
    TEST_ASSERT_EQUAL(1, a.arg);
    TEST_ASSERT_EQUAL(40, a.x);
    // The photo menu: Mở · Đặt làm hình nền · — · Xoá · — · Thuộc tính (P-2026-11-29.39: all lit).
    s.menu = XPCore::MENU_FILE_PHOTO;
    s.menuX = 97; s.menuY = 100;
    a = leftClick(s, 120, 100 + 2 + 8, false);
    TEST_ASSERT_EQUAL(ACT_FILE, a.kind);
    TEST_ASSERT_EQUAL(FILE_OPEN, a.arg);
    TEST_ASSERT_EQUAL(FILE_WALLPAPER, leftClick(s, 120, 100 + 2 + 17 + 8, false).arg);
    a = leftClick(s, 120, 100 + 2 + 2 * 17 + 7 + 8, false);
    TEST_ASSERT_EQUAL(FILE_DELETE, a.arg);
    TEST_ASSERT_EQUAL(FILE_PROPS, leftClick(s, 120, 100 + 2 + 3 * 17 + 2 * 7 + 8, false).arg);
    TEST_ASSERT_EQUAL(ACT_MENU_CLOSE, leftClick(s, 20, 60, false).kind);
    // Keys: Mở → Đặt làm hình nền → … → Thuộc tính → Mở.
    s.hover = 0;
    TEST_ASSERT_EQUAL(1, keyAction(s, KEY_DOWN, 0, false).arg);
    s.hover = 3;
    TEST_ASSERT_EQUAL(0, keyAction(s, KEY_DOWN, 0, false).arg);
    // Thùng rác: Khôi phục · — · Cắt (dim) · — · Xoá · — · Thuộc tính (dim).
    s.menu = XPCore::MENU_FILE_TRASH;
    s.menuX = 70; s.menuY = 80;
    TEST_ASSERT_EQUAL(FILE_RESTORE, leftClick(s, 90, 80 + 2 + 8, false).arg);
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(s, 90, 80 + 2 + 17 + 7 + 8, false).kind);
    TEST_ASSERT_EQUAL(FILE_DELETE, leftClick(s, 90, 80 + 2 + 2 * 17 + 2 * 7 + 8, false).arg);
    TEST_ASSERT_EQUAL_STRING("purge", ExplorerCore::confirmWhat(ExplorerCore::CONFIRM_PURGE));
    TEST_ASSERT_EQUAL_STRING("delete", ExplorerCore::confirmWhat(ExplorerCore::CONFIRM_DELETE));
    TEST_ASSERT_EQUAL_STRING("empty", ExplorerCore::confirmWhat(ExplorerCore::CONFIRM_EMPTY));
}

// P-2026-11-29.33: clicks in Start › All Programs' folders.
void test_start_folders_click() {
    using namespace InputCore;
    Scene s;
    s.menu = XPCore::MENU_START;
    s.all = true;
    PointerCore::startLayout(startIn("agent,fun"), s.start);
    const PointerCore::Rect games = s.start.subRow[1];
    Action a = leftClick(s, games.x + 20, games.y + 5, false);
    TEST_ASSERT_EQUAL(ACT_FOLDER, a.kind);
    TEST_ASSERT_EQUAL(PointerCore::F_GAMES, a.arg);
    TEST_ASSERT_EQUAL(ACT_FOLDER, leftClick(s, 180, 4 + 5, false).kind);        // Phụ kiện
    TEST_ASSERT_EQUAL(PointerCore::F_ACCESSORIES, leftClick(s, 180, 4 + 5, false).arg);
    s.folder = PointerCore::F_GAMES;
    a = leftClick(s, 40, 30, false);                                          // Dò mìn in the folder menu
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_MINES, a.prog);
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(s, 40, 23, false).kind);            // its frame
    TEST_ASSERT_EQUAL(CursorCore::SHAPE_HAND, shapeAt(s, 40, 30));
    s.folder = PointerCore::F_ACCESSORIES;
    a = leftClick(s, 40, 10, false);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_NOTE, a.prog);
    TEST_ASSERT_EQUAL(XPCore::PROG_CALC, leftClick(s, 40, 30, false).prog);
    s.folder = PointerCore::F_GAMES;
    TEST_ASSERT_EQUAL(XPCore::PROG_FREECELL, leftClick(s, 40, 50, false).prog);   // P-2026-11-29.41: the middle one
    // A program row of the sub-menu opens it, as before.
    a = leftClick(s, 180, s.start.subRow[2].y + 5, false);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLAUDE, a.prog);
    // Máy tính bỏ túi in the left column's 3 opened last (P-2026-11-29.33).
    PointerCore::startLayout(startIn("agent,fun", false, {XPCore::PROG_CALC}), s.start);
    TEST_ASSERT_EQUAL(PointerCore::S_CALC, s.start.item[2]);
    s.all = false;
    a = leftClick(s, 40, s.start.row[2].y + 5, false);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CALC, a.prog);
}

// P-2026-11-27.25: Dò mìn on the desktop — column 1 before the trash, column 2 when column 1 is full.
// P-2026-11-27.25 Dò mìn: the board the app sends, the cell under a point, the LEDs, the clock.
void test_mines_view() {
    using namespace Mines;
    View v;
    TEST_ASSERT_EQUAL('.', v.cell[80]);
    char b[kCells + 1];
    memset(b, '.', kCells); b[kCells] = 0;
    b[0] = '1'; b[10] = 'F'; b[80] = 'X';
    TEST_ASSERT_TRUE(parseBoard(b, v.cell));
    TEST_ASSERT_EQUAL('F', v.cell[10]);
    b[5] = '?';                                                  // XP's ? mark is dropped (P-.25)
    TEST_ASSERT_FALSE(parseBoard(b, v.cell));
    TEST_ASSERT_EQUAL('.', v.cell[5]);
    TEST_ASSERT_FALSE(parseBoard("..F", v.cell));
    TEST_ASSERT_EQUAL(FACE_COOL, faceOf("cool"));
    TEST_ASSERT_EQUAL(-1, faceOf("sad"));
    TEST_ASSERT_EQUAL_STRING("dead", faceName(FACE_DEAD));
    // Cells (52 + 15c, 75 + 15r) — P-2026-11-29.37, under the menu bar.
    TEST_ASSERT_EQUAL(0, cellAt(52, 75));
    TEST_ASSERT_EQUAL(10, cellAt(52 + 15 + 14, 75 + 15));
    TEST_ASSERT_EQUAL(80, cellAt(52 + 15 * 8 + 14, 75 + 15 * 8 + 14));
    TEST_ASSERT_EQUAL(-1, cellAt(51, 80));
    TEST_ASSERT_EQUAL(-1, cellAt(52 + 135, 80));
    // LEDs: 010, -01, capped 999.
    uint8_t d[3];
    ledDigits(10, d);
    TEST_ASSERT_EQUAL_HEX8(0x7E, d[0]); TEST_ASSERT_EQUAL_HEX8(0x30, d[1]); TEST_ASSERT_EQUAL_HEX8(0x7E, d[2]);
    ledDigits(-1, d);
    TEST_ASSERT_EQUAL_HEX8(kSegMinus, d[0]); TEST_ASSERT_EQUAL_HEX8(0x7E, d[1]); TEST_ASSERT_EQUAL_HEX8(0x30, d[2]);
    ledDigits(1500, d);
    TEST_ASSERT_EQUAL_HEX8(0x7B, d[0]);
    // The clock runs on from what the app sent, stops at 999, stands when not running.
    v.secs = 12; v.run = true;
    TEST_ASSERT_EQUAL(15, shownSecs(v, 1000, 4500));
    v.secs = 998;
    TEST_ASSERT_EQUAL(999, shownSecs(v, 0, 60000));
    v.run = false;
    TEST_ASSERT_EQUAL(998, shownSecs(v, 0, 60000));
}

// P-2026-11-29.44: Explorer › Tài liệu của tôi / Kết nối mạng; Lên as XP.
void test_explorer_docs_net() {
    using namespace ExplorerCore;
    View v;
    v = go(v, PLACE_DOCS);
    TEST_ASSERT_EQUAL(HIT_ITEM, hitAt(v, 100, 90, 0, 0).kind);
    TEST_ASSERT_EQUAL(0, hitAt(v, 100, 90, 0, 0).value);        // Ảnh của tôi
    TEST_ASSERT_EQUAL(1, hitAt(v, 100, 135, 0, 0).value);       // Video của tôi (P-.46; its "N tệp" line too)
    TEST_ASSERT_EQUAL(2, hitAt(v, 100, 170, 0, 0).value);       // Ghi chú (P-.46: row 3)
    TEST_ASSERT_EQUAL(-1, hitAt(v, 100, 190, 0, 0).value);      // empty: drops the selection
    TEST_ASSERT_EQUAL(HIT_UP, hitAt(v, 120, 50, 0, 0).kind);
    TEST_ASSERT_TRUE(upToDesktop(PLACE_DOCS));
    TEST_ASSERT_EQUAL(PLACE_DOCS, goUp(v).place);               // the caller closes the window (Màn nền)
    v = moveRow(v, 1);
    TEST_ASSERT_EQUAL(0, v.sel);                                // nothing selected → the first
    v = moveRow(v, 1);
    TEST_ASSERT_EQUAL(1, v.sel);
    TEST_ASSERT_EQUAL(2, moveRow(v, 1).sel);                    // P-.46: Ghi chú is the 3rd
    TEST_ASSERT_EQUAL(2, moveRow(moveRow(v, 1), 1).sel);        // stays on the last
    View p = go(v, PLACE_PHOTOS);
    TEST_ASSERT_EQUAL(PLACE_DOCS, goUp(p).place);               // Ảnh của tôi → Tài liệu của tôi
    View t = go(View(), PLACE_TRASH);
    TEST_ASSERT_EQUAL(PLACE_COMPUTER, goUp(t).place);
    View n = go(View(), PLACE_NET);
    TEST_ASSERT_EQUAL(0, hitAt(n, 100, 100, 0, 0).value);       // Kết nối không dây (9, 82, 211×44)
    TEST_ASSERT_EQUAL(-1, hitAt(n, 100, 140, 0, 0).value);
    TEST_ASSERT_EQUAL(1, rowItems(PLACE_NET));
    TEST_ASSERT_EQUAL(0, rowItems(PLACE_PHOTOS));
}

// P-2026-11-29.44 XP-Net-Status: tabs, Đóng, Sửa chữa (Hỗ trợ only), the signal bars, the time.
void test_netstat() {
    using namespace NetStat;
    View v{TAB_GENERAL, -1};
    TEST_ASSERT_EQUAL(HIT_TAB, hitAt(v, 60, 33).kind);
    TEST_ASSERT_EQUAL(TAB_SUPPORT, hitAt(v, 60, 33).value);
    TEST_ASSERT_EQUAL(TAB_GENERAL, hitAt(v, 20, 33).value);
    TEST_ASSERT_EQUAL(HIT_CLOSE, hitAt(v, 190, 195).kind);
    TEST_ASSERT_EQUAL(HIT_NONE, hitAt(v, 180, 165).kind);       // Sửa chữa is not on Chung
    v.tab = TAB_SUPPORT;
    TEST_ASSERT_EQUAL(HIT_REPAIR, hitAt(v, 180, 165).kind);
    TEST_ASSERT_EQUAL(5, bars(-50, true));
    TEST_ASSERT_EQUAL(4, bars(-60, true));
    TEST_ASSERT_EQUAL(3, bars(-70, true));
    TEST_ASSERT_EQUAL(2, bars(-80, true));
    TEST_ASSERT_EQUAL(1, bars(-90, true));
    TEST_ASSERT_EQUAL(0, bars(-50, false));
    TEST_ASSERT_EQUAL(134, barRect(0).y);                       // bottom y 138, 4 + 3k tall, x 192 + 6k
    TEST_ASSERT_EQUAL(122, barRect(4).y);
    TEST_ASSERT_EQUAL(216, barRect(4).x);
    char b[20];
    elapsedText(2 * 3600 + 14 * 60 + 33, b, sizeof(b));
    TEST_ASSERT_EQUAL_STRING("02:14:33", b);
    ipText(0x2A01A8C0u, b, sizeof(b));
    TEST_ASSERT_EQUAL_STRING("192.168.1.42", b);
}

// R-DK-34 (app design 2026-11-29.16): the text datagram 'G' 'T' 1 seq len bytes — whole UTF-8 letters, ≤ 32 bytes.
void test_text_datagram() {
    using namespace InputCore;
    const uint8_t ok[] = {'G', 'T', 1, 0x01, 0x02, 3, 'c', 0xC3, 0xB4};   // "cô"
    uint16_t seq = 0; const uint8_t* b = nullptr; uint8_t len = 0;
    TEST_ASSERT_TRUE(parseText(ok, sizeof(ok), seq, b, len));
    TEST_ASSERT_EQUAL(0x0102, seq);
    TEST_ASSERT_EQUAL(3, len);
    TEST_ASSERT_EQUAL(ok + 6, b);
    const uint8_t cut[] = {'G', 'T', 1, 0, 1, 2, 'c', 0xC3};             // a letter cut in two
    TEST_ASSERT_FALSE(parseText(cut, sizeof(cut), seq, b, len));
    const uint8_t badLen[] = {'G', 'T', 1, 0, 1, 4, 'a', 'b', 'c'};     // len says 4, 3 came
    TEST_ASSERT_FALSE(parseText(badLen, sizeof(badLen), seq, b, len));
    const uint8_t empty[] = {'G', 'T', 1, 0, 1, 0};
    TEST_ASSERT_FALSE(parseText(empty, sizeof(empty), seq, b, len));
    const uint8_t key[] = {'G', 'K', 1, 0, 1, 0, KEY_ENTER};
    TEST_ASSERT_FALSE(parseText(key, sizeof(key), seq, b, len));
    uint8_t big[6 + 33] = {'G', 'T', 1, 0, 1, 33};
    for (int i = 6; i < 39; i++) big[i] = 'a';
    TEST_ASSERT_FALSE(parseText(big, sizeof(big), seq, b, len));        // > 32 bytes
    big[5] = 32;
    TEST_ASSERT_TRUE(parseText(big, 38, seq, b, len));
    const uint8_t viet[] = {0xE1, 0xBB, 0x87, 'n'};                      // "ện"
    TEST_ASSERT_TRUE(utf8Whole(viet, 4));
    const uint8_t stray[] = {0x87, 'n'};
    TEST_ASSERT_FALSE(utf8Whole(stray, 2));
    KeyPress kp;
    TEST_ASSERT_FALSE(parseKey(ok, sizeof(ok), kp));                    // not a key
}

void test_desk_icons_fun() {
    using namespace XPCore;
    DeskIcon ic[kDeskMax];
    // P-2026-11-29.44: no icon for Ảnh / Dò mìn any more (XP has none; they open from Start).
    int n = deskIcons("photo,fun", ic);
    TEST_ASSERT_EQUAL(4, n);
    for (int i = 0; i < n; i++) {
        TEST_ASSERT_NOT_EQUAL(PROG_MINES, ic[i].prog);
        TEST_ASSERT_NOT_EQUAL(PROG_PHOTO, ic[i].prog);
    }
    TEST_ASSERT_EQUAL(PROG_MINES, progOf("mines"));
    TEST_ASSERT_EQUAL(ICON_MINES, iconFor("Mines"));
}

void test_pointer_turnoff_and_hot() {
    using namespace PointerCore;
    TEST_ASSERT_EQUAL(TO_STANDBY, turnOffHit(50, 100));
    TEST_ASSERT_EQUAL(TO_OFF, turnOffHit(120, 100));
    TEST_ASSERT_EQUAL(TO_RESTART, turnOffHit(190, 100));
    TEST_ASSERT_EQUAL(TO_CANCEL, turnOffHit(190, 160));
    TEST_ASSERT_EQUAL(-1, turnOffHit(85, 100));
    XPCore::BarState bar;
    bar.prog[0] = 0; bar.prog[1] = 2;
    TEST_ASSERT_EQUAL(0, hotAt(bar, true, 80, 225));
    TEST_ASSERT_EQUAL(1, hotAt(bar, true, 110, 225));
    TEST_ASSERT_EQUAL(kHotNone, hotAt(bar, true, 140, 225));    // empty slot
    TEST_ASSERT_EQUAL(kHotNone, hotAt(bar, true, 20, 225));     // start never lights
    TEST_ASSERT_EQUAL(kHotClose, hotAt(bar, true, 228, 11));
    TEST_ASSERT_EQUAL(kHotMin, hotAt(bar, true, 192, 11));
    TEST_ASSERT_EQUAL(kHotNone, hotAt(bar, true, 210, 11));     // □ is off
    TEST_ASSERT_EQUAL(kHotNone, hotAt(bar, false, 228, 11));    // desktop: no title bar
    TEST_ASSERT_EQUAL(XPCore::kBtnY, hotRect(1).y);
}

// R-DK-18/19: another item lit is the same menu (only the menu repaints).
void test_menu_hover_same_menu() {
    using namespace Control;
    Menu a; a.kind = XPCore::MENU_WINDOW; a.x = 71; a.y = 100;
    Menu b = a; b.hover = 3;
    TEST_ASSERT_EQUAL(-1, a.hover);
    TEST_ASSERT_TRUE(sameMenu(a, b));
    b.y = 90;
    TEST_ASSERT_FALSE(sameMenu(a, b));
    Menu c = a; c.minimized = true;
    TEST_ASSERT_FALSE(sameMenu(a, c));
}

void test_cursor_box_clipped() {
    using namespace CursorCore;
    const Glyph& a = kGlyphs[SHAPE_ARROW];
    Box m = boxOf(100, 50, a);                                   // hotspot = tip (0, 0)
    TEST_ASSERT_EQUAL(100, m.x); TEST_ASSERT_EQUAL(50, m.y);
    TEST_ASSERT_EQUAL(12, m.w);  TEST_ASSERT_EQUAL(19, m.h);
    Box e = boxOf(235, 230, a);                                  // runs off the bottom-right
    TEST_ASSERT_EQUAL(5, e.w); TEST_ASSERT_EQUAL(10, e.h);
    const Glyph& w = kGlyphs[SHAPE_WAIT];
    Box t = boxOf(230, 225, w);                                  // hotspot at the tip, runs off the corner
    TEST_ASSERT_EQUAL(230, t.x); TEST_ASSERT_EQUAL(225, t.y);
    TEST_ASSERT_EQUAL(10, t.w); TEST_ASSERT_EQUAL(15, t.h);
    TEST_ASSERT_TRUE(overlaps(m, boxOf(105, 60, a)));
    TEST_ASSERT_FALSE(overlaps(m, boxOf(112, 50, a)));           // side by side
    TEST_ASSERT_FALSE(overlaps(m, Box()));
}


// P-2026-11-28.28: Task Manager's numbers.
void test_perf_core() {
    using namespace Perf;
    TEST_ASSERT_EQUAL(0, cpuPct(0, 0));
    TEST_ASSERT_EQUAL(0, cpuPct(1000000, 1000000));
    TEST_ASSERT_EQUAL(12, cpuPct(880000, 1000000));
    TEST_ASSERT_EQUAL(100, cpuPct(0, 1000000));
    TEST_ASSERT_EQUAL(0, cpuPct(2000000, 1000000));        // idle longer than the window: not negative
    TEST_ASSERT_EQUAL(0, memPct(40000, 30000));
    TEST_ASSERT_EQUAL(50, memPct(15000, 30000));
    TEST_ASSERT_EQUAL(0, rssiPct(0));                       // not connected
    TEST_ASSERT_EQUAL(0, rssiPct(-100));
    TEST_ASSERT_EQUAL(100, rssiPct(-40));
    TEST_ASSERT_EQUAL(70, rssiPct(-58));
    TEST_ASSERT_EQUAL(0, ledsLit(0));
    TEST_ASSERT_EQUAL(1, ledsLit(12));                      // XPTaskMgrPerf: 12 % lights the bottom step
    TEST_ASSERT_EQUAL(2, ledsLit(48));                      // P-2026-11-29.36: 4 steps
    TEST_ASSERT_EQUAL(4, ledsLit(100));
    // Graph: 38 points, newest at x 225 → oldest at x 77 (XP-TaskMgr-Perf); 0 % on the bottom row.
    TEST_ASSERT_EQUAL(77, pointX(225, kCpuN, 0));
    TEST_ASSERT_EQUAL(225, pointX(225, kCpuN, kCpuN - 1));
    TEST_ASSERT_EQUAL(41, pointX(229, kNetN, 0));
    TEST_ASSERT_EQUAL(91, pointY(56, 36, 0));
    TEST_ASSERT_EQUAL(56, pointY(56, 36, 100));
    Ring<4> r;
    TEST_ASSERT_EQUAL(0, r.n);
    for (int i = 1; i <= 6; i++) r.push((uint8_t)(i * 10));
    TEST_ASSERT_EQUAL(4, r.n);
    TEST_ASSERT_EQUAL(30, r.at(0));                         // oldest kept
    TEST_ASSERT_EQUAL(60, r.at(3));
    r.push(250);
    TEST_ASSERT_EQUAL(100, r.at(3));                        // clamped
    char b[20];
    uptime(14, b, sizeof(b));            TEST_ASSERT_EQUAL_STRING("14P", b);
    uptime(3 * 60 + 14, b, sizeof(b));   TEST_ASSERT_EQUAL_STRING("3G 14P", b);
    uptime(2 * 1440 + 3 * 60 + 14, b, sizeof(b)); TEST_ASSERT_EQUAL_STRING("2NG 3G 14P", b);
}

// P-2026-11-28.28–.32: the new programs — names, icons, frames, Start's list.
void test_new_programs() {
    using namespace XPCore;
    TEST_ASSERT_EQUAL(PROG_TASKMGR, progOf("taskmgr"));
    TEST_ASSERT_EQUAL(PROG_CALC, progOf("Calc"));
    TEST_ASSERT_EQUAL(PROG_DISPLAY, progOf("Display"));
    TEST_ASSERT_EQUAL(PROG_EXPLORER, progOf("Explorer"));
    TEST_ASSERT_EQUAL(ICON_TASKMGR, progIcon(PROG_TASKMGR));
    TEST_ASSERT_TRUE(colorIcon(ICON_CALC));
    TEST_ASSERT_FALSE(colorIcon(ICON_MINES));
    TEST_ASSERT_EQUAL_STRING("Trình quản lý tác vụ", frameOf("TaskMgr").title);
    TEST_ASSERT_EQUAL_STRING("Máy tính bỏ túi", frameOf("Calc").title);
    explorerIcon() = ICON_TRASH_FULL;
    TEST_ASSERT_EQUAL_STRING("Thùng rác", frameOf("Explorer").title);
    TEST_ASSERT_EQUAL(ICON_TRASH_FULL, progIcon(PROG_EXPLORER));
    explorerIcon() = ICON_COMPUTER;
    TEST_ASSERT_EQUAL_STRING("Máy tính", frameOf("Explorer").title);
    TEST_ASSERT_EQUAL(BTN_NONE, buttonFor("TaskMgr"));
    // Calculator = skill Giải trí; system windows never in Start's "most used".
    Installed in = installedOf("agent,fun", false);
    TEST_ASSERT_TRUE(installed(in, PROG_CALC));
    in = installedOf("agent", false);
    TEST_ASSERT_FALSE(installed(in, PROG_CALC));
    int8_t recent[kRecentN] = {PROG_NONE, PROG_NONE, PROG_NONE};
    noteRecent(recent, PROG_TASKMGR);
    noteRecent(recent, PROG_EXPLORER);
    TEST_ASSERT_EQUAL(PROG_NONE, recent[0]);
    noteRecent(recent, PROG_CALC);                          // P-2026-11-29.33: in the list as every program
    TEST_ASSERT_EQUAL(PROG_CALC, recent[0]);
}

// P-2026-11-28.29: Alt+Tab box geometry and order.
void test_alttab_geometry() {
    using namespace XPCore;
    AltTabBox b = altTabBox(3);
    TEST_ASSERT_EQUAL(40, b.x); TEST_ASSERT_EQUAL(69, b.y); TEST_ASSERT_EQUAL(160, b.w); TEST_ASSERT_EQUAL(76, b.h);
    int x, y;
    altTabTile(b, 1, x, y);
    TEST_ASSERT_EQUAL(100, x); TEST_ASSERT_EQUAL(77, y);           // XP-AltTab-3: chosen frame at (101, 77)
    b = altTabBox(1);
    altTabTile(b, 0, x, y);
    TEST_ASSERT_EQUAL(100, x);                                     // XP-AltTab-1: one tile, centred
    b = altTabBox(6);
    TEST_ASSERT_EQUAL(14, b.x); TEST_ASSERT_EQUAL(50, b.y); TEST_ASSERT_EQUAL(212, b.w); TEST_ASSERT_EQUAL(114, b.h);
    altTabTile(b, 5, x, y);
    TEST_ASSERT_EQUAL(20, x); TEST_ASSERT_EQUAL(96, y);            // second row starts on the left
    const int8_t open[] = {PROG_CLAUDE, PROG_WEATHER, PROG_CLOCK};
    int8_t out[4];
    TEST_ASSERT_EQUAL(3, altTabOrder(open, 3, PROG_WEATHER, out));
    TEST_ASSERT_EQUAL(PROG_WEATHER, out[0]);                       // the top window first
    TEST_ASSERT_EQUAL(PROG_CLOCK, out[1]);                         // then newest opened
    TEST_ASSERT_EQUAL(PROG_CLAUDE, out[2]);
    TEST_ASSERT_EQUAL(1, altTabSel(-1, 3));                        // XP: the second is chosen on open
    TEST_ASSERT_EQUAL(0, altTabSel(-1, 1));
    TEST_ASSERT_EQUAL(-1, altTabSel(0, 0));
    TEST_ASSERT_EQUAL(0, altTabSel(3, 3));                         // wraps
}

// P-2026-11-28.31: Máy tính bỏ túi keys.
void test_calc_core() {
    using namespace CalcCore;
    char b[12];
    label(0, b, sizeof(b));        TEST_ASSERT_EQUAL_STRING("MC", b);
    label(5, b, sizeof(b));        TEST_ASSERT_EQUAL_STRING("sqrt", b);
    label(23, b, sizeof(b));       TEST_ASSERT_EQUAL_STRING("=", b);
    label(KEY_BACK, b, sizeof(b)); TEST_ASSERT_EQUAL_STRING("Backspace", b);
    label(KEY_C, b, sizeof(b));    TEST_ASSERT_EQUAL_STRING("C", b);
    label(99, b, sizeof(b));       TEST_ASSERT_EQUAL_STRING("", b);
    TEST_ASSERT_TRUE(blueKey(1));                  // 7
    TEST_ASSERT_TRUE(blueKey(20));                 // +/-
    TEST_ASSERT_FALSE(blueKey(4));                 // /
    TEST_ASSERT_FALSE(blueKey(18));                // M+
    TEST_ASSERT_FALSE(blueKey(KEY_CE));
    const Rect r = key(23);
    TEST_ASSERT_EQUAL(198, r.x); TEST_ASSERT_EQUAL(180, r.y);    // P-2026-11-29.36 XP-Calc-Menu: "=" at (198, 180)
    TEST_ASSERT_EQUAL(23, keyAt(210, 190));
    TEST_ASSERT_EQUAL(KEY_BACK, keyAt(60, 80));
    TEST_ASSERT_EQUAL(KEY_NONE, keyAt(43, 100));                // the gap between keys
    View v;
    setDisplay(v, "12345678901234567890");
    TEST_ASSERT_EQUAL(kDisplayMax, (int)strlen(v.display));
}

// P-2026-11-28.30: Display Properties — pending values over the saved ones, Áp dụng, slider, hot buttons.
void test_display_props_core() {
    using namespace DisplayCore;
    const Saved sv{2, 2, 80, true, true};
    View v;
    TEST_ASSERT_FALSE(dirty(v, sv));                       // nothing pending: Áp dụng dim
    Shown o = shown(v, sv);
    TEST_ASSERT_EQUAL(80, o.bright);
    v.bright = 80;
    TEST_ASSERT_FALSE(dirty(v, sv));                       // same as saved
    v.saver = 1;
    TEST_ASSERT_TRUE(dirty(v, sv));
    TEST_ASSERT_EQUAL(1, shown(v, sv).saver);
    v = View(); v.invert = 0;
    TEST_ASSERT_TRUE(dirty(v, sv));
    TEST_ASSERT_FALSE(shown(v, sv).invert);
    TEST_ASSERT_EQUAL(106, thumbX(80));                    // XP-Display-Settings: thumb (101, 137) 11 wide
    TEST_ASSERT_EQUAL(20, tickX(0));
    TEST_ASSERT_EQUAL(74, tickX(5));
    TEST_ASSERT_EQUAL(127, tickX(10));
    TEST_ASSERT_EQUAL(3, wallRows(true));
    TEST_ASSERT_EQUAL(2, wallRows(false));
    TEST_ASSERT_EQUAL(BTN_OK, hotAt(60, 195, false));
    TEST_ASSERT_EQUAL(BTN_NONE, hotAt(190, 195, false));   // Áp dụng dim: never hot
    TEST_ASSERT_EQUAL(BTN_APPLY, hotAt(190, 195, true));
    TEST_ASSERT_EQUAL(BTN_NONE, hotAt(60, 150, true));
}

// P-2026-11-28.32: Explorer texts and geometry.
// Plan thiet-bi-la-may-tinh, stage 1: the device works out what a click does.
void test_input_mouse_packets() {
    using namespace InputCore;
    Mouse m; m.seq = 0x1234; m.buttons = kLeft; m.x = 10; m.y = 230;
    uint8_t b[8];
    encodeMouse(m, b);
    Mouse r;
    TEST_ASSERT_TRUE(parseMouse(b, 8, r));
    TEST_ASSERT_EQUAL(0x1234, r.seq);
    TEST_ASSERT_EQUAL(kLeft, r.buttons);
    TEST_ASSERT_EQUAL(230, r.y);
    CursorCore::Packet v1;
    TEST_ASSERT_FALSE(CursorCore::parse(b, 8, v1));            // the v1 parser leaves v2 alone
    b[3] = 7;
    TEST_ASSERT_FALSE(parseMouse(b, 8, r));                    // unknown button bits
    Press pr[2];
    TEST_ASSERT_EQUAL(1, pressesOf(0, kLeft, pr));
    TEST_ASSERT_EQUAL(PRESS_LEFT, pr[0]);
    TEST_ASSERT_EQUAL(0, pressesOf(kLeft, kLeft, pr));         // held: no new press
    TEST_ASSERT_EQUAL(0, pressesOf(kLeft, 0, pr));             // release
    TEST_ASSERT_EQUAL(2, pressesOf(0, kLeft | kRight, pr));
    TEST_ASSERT_EQUAL(PRESS_RIGHT, pr[1]);
}

void test_input_double_click() {
    using namespace InputCore;
    ClickTrack t;
    TEST_ASSERT_FALSE(doubleClick(t, 1000, 50, 50));
    TEST_ASSERT_TRUE(doubleClick(t, 1400, 53, 47));            // <= 500 ms, <= 4 px
    TEST_ASSERT_FALSE(doubleClick(t, 1500, 53, 47));           // a third press starts over
    TEST_ASSERT_FALSE(doubleClick(t, 2100, 53, 47));           // > 500 ms after
    TEST_ASSERT_FALSE(doubleClick(t, 2200, 60, 47));           // > 4 px away
}

static InputCore::Scene deskScene(const char* skills = "agent,weather,clock") {
    InputCore::Scene s;
    s.desktop = true;
    s.bar.trayWeather = true;
    s.nIcons = XPCore::deskIcons(skills, s.icons);
    return s;
}

void test_input_desktop_and_taskbar() {
    using namespace InputCore;
    Scene s = deskScene();
    // Desktop: a click selects (XP), a double click opens; the Recycle Bin opens Thung rac; an empty spot drops it.
    Action a = leftClick(s, 40, 180, false);                    // Claude's shortcut (row y 166)
    TEST_ASSERT_EQUAL(ACT_SELECT, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLAUDE, a.prog);
    a = leftClick(s, 40, 180, true);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLAUDE, a.prog);
    // P-2026-11-29.44: the system icons open Explorer there — Tài liệu của tôi (its 2nd label line too), Máy tính,
    // Nơi mạng → Kết nối mạng.
    a = leftClick(s, 40, 55, true);
    TEST_ASSERT_EQUAL(XPCore::PROG_EXPLORER, a.prog);
    TEST_ASSERT_EQUAL(kPlaceDocs, a.arg);
    a = leftClick(s, 40, 80, true);
    TEST_ASSERT_EQUAL(kPlaceComputer, a.arg);
    a = leftClick(s, 40, 130, true);
    TEST_ASSERT_EQUAL(kPlaceNet, a.arg);
    TEST_ASSERT_EQUAL(XPCore::PROG_CODEX, leftClick(s, 112, 20, true).prog);   // column 2
    // Right click on a system icon: its menu, Thuộc tính dim (no System Properties here).
    a = rightClick(s, 40, 80, 0);
    TEST_ASSERT_EQUAL(XPCore::MENU_ICON_PROG, a.arg);
    TEST_ASSERT_TRUE(a.min);
    const int binY = s.icons[s.nIcons - 1].y + 10, binX = s.icons[s.nIcons - 1].cx;
    a = leftClick(s, binX, binY, true);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_EXPLORER, a.prog);
    TEST_ASSERT_EQUAL(kPlaceTrash, a.arg);
    TEST_ASSERT_EQUAL(XPCore::kDeskTrash, leftClick(s, binX, binY, false).prog);
    a = leftClick(s, 200, 100, false);
    TEST_ASSERT_EQUAL(ACT_SELECT, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_NONE, a.prog);
    TEST_ASSERT_EQUAL(CursorCore::SHAPE_ARROW, shapeAt(s, 40, 20));   // XP keeps the arrow over icons
    // Taskbar: start, a window's button, an empty slot, the tray icon (Thoi tiet), the tray clock (Ngay va Gio).
    TEST_ASSERT_EQUAL(ACT_START, leftClick(s, 20, 225, false).kind);
    s.bar.prog[0] = XPCore::PROG_CLAUDE;
    a = leftClick(s, XPCore::buttonX(0) + 5, 225, false);
    TEST_ASSERT_EQUAL(ACT_TASKBAR, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLAUDE, a.prog);
    TEST_ASSERT_EQUAL(CursorCore::SHAPE_HAND, shapeAt(s, XPCore::buttonX(0) + 5, 225));
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(s, XPCore::buttonX(1) + 5, 225, false).kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_WEATHER, leftClick(s, 185, 225, false).prog);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLOCK, leftClick(s, 220, 225, false).prog);
}

void test_input_caption_start_turnoff() {
    using namespace InputCore;
    Scene w;
    w.caption = true;
    w.shown = XPCore::PROG_WEATHER;
    TEST_ASSERT_EQUAL(ACT_MINIMIZE, leftClick(w, 190, 10, false).kind);
    TEST_ASSERT_EQUAL(ACT_CLOSE, leftClick(w, 226, 10, false).kind);
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(w, 208, 10, false).kind);      // the maximize button is always off
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(w, 100, 100, false).kind);     // the inside: a later stage
    // Start open: a pinned program, All Programs, Desktop, Thiet bi = My Computer, the bottom band -> Tat may tinh,
    // Cai dat (no window drawn yet) -> nothing, the start button -> closes, outside -> closes.
    Scene s = deskScene();
    s.menu = XPCore::MENU_START;
    PointerCore::startLayout(startIn("agent,weather,clock"), s.start);
    Action a = leftClick(s, 60, 40, false);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLAUDE, a.prog);
    TEST_ASSERT_EQUAL(ACT_START_ALL, leftClick(s, 60, 175, false).kind);
    // P-2026-11-29.36: Ảnh → Explorer › Ảnh của tôi, Máy tính → Explorer › Máy tính, Cài đặt, Đăng xuất → its box.
    a = leftClick(s, 190, 45, false);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_EXPLORER, a.prog);
    TEST_ASSERT_EQUAL(kPlacePhotos, a.arg);
    a = leftClick(s, 190, 65, false);
    TEST_ASSERT_EQUAL(XPCore::PROG_EXPLORER, a.prog);
    TEST_ASSERT_EQUAL(kPlaceComputer, a.arg);
    a = leftClick(s, 190, 95, false);                             // Cài đặt (P-2026-11-29.34)
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CONTROL, a.prog);
    a = leftClick(s, 190, 145, false);                            // Tìm kiếm (P-2026-11-29.45)
    TEST_ASSERT_EQUAL(XPCore::PROG_SEARCH, a.prog);
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(s, 190, 185, false).kind);                 // nothing there
    TEST_ASSERT_EQUAL(ACT_LOGOFF_BOX, leftClick(s, 30, 200, false).kind);
    TEST_ASSERT_EQUAL(ACT_TURNOFF_BOX, leftClick(s, 200, 200, false).kind);
    TEST_ASSERT_EQUAL(ACT_START, leftClick(s, 20, 225, false).kind);
    TEST_ASSERT_EQUAL(ACT_START_CLOSE, leftClick(s, 150, 230, false).kind);
    TEST_ASSERT_EQUAL(CursorCore::SHAPE_HAND, shapeAt(s, 60, 40));
    // All Programs: a sub-menu row opens its program.
    s.all = true;
    const PointerCore::Rect r = s.start.subRow[0];
    a = leftClick(s, r.x + 5, r.y + 5, false);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLAUDE, a.prog);
    // Tat may tinh: modal, its four buttons.
    Scene t;
    t.menu = XPCore::MENU_TURNOFF;
    TEST_ASSERT_EQUAL(ACT_STANDBY, leftClick(t, 50, 100, false).kind);
    TEST_ASSERT_EQUAL(ACT_POWER_OFF, leftClick(t, 120, 100, false).kind);
    TEST_ASSERT_EQUAL(ACT_RESTART, leftClick(t, 190, 100, false).kind);
    TEST_ASSERT_EQUAL(ACT_TURNOFF_CLOSE, leftClick(t, 180, 160, false).kind);
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(t, 10, 10, false).kind);
}

void test_windows_z_order() {
    Control::Windows w;
    Control::adopt(w, XPCore::PROG_CLAUDE);
    Control::adopt(w, XPCore::PROG_WEATHER);
    Control::adopt(w, XPCore::PROG_CLOCK);
    Control::adopt(w, XPCore::PROG_WEATHER);          // Weather on top again
    Control::closeWindow(w, XPCore::PROG_WEATHER);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLOCK, w.top);       // the one activated before it
    TEST_ASSERT_EQUAL(2, w.n);
    Control::minimizeWindow(w, XPCore::PROG_CLOCK);
    TEST_ASSERT_EQUAL(XPCore::PROG_NONE, w.top);
    Control::adopt(w, XPCore::PROG_CLAUDE);
    Control::closeWindow(w, XPCore::PROG_CLAUDE);
    TEST_ASSERT_EQUAL(XPCore::PROG_NONE, w.top);        // only a minimized one is left: the desktop
    Control::Windows a;
    a.open[0] = XPCore::PROG_CLAUDE; a.open[1] = XPCore::PROG_PHOTO; a.n = 2; a.top = XPCore::PROG_CLAUDE;
    Control::zFromOpen(a);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLAUDE, a.z[a.zn - 1]);
    Control::closeWindow(a, XPCore::PROG_CLAUDE);
    TEST_ASSERT_EQUAL(XPCore::PROG_PHOTO, a.top);
    Control::showDesktop(a);
    TEST_ASSERT_EQUAL(XPCore::PROG_NONE, a.top);
}

// Stage 3: right-click menus and keys on the device.
void test_input_context_menus() {
    using namespace InputCore;
    Scene s = deskScene();
    // Right click: an empty spot of the desktop -> the desktop menu there (kept inside the screen).
    Action a = rightClick(s, 200, 150, 0);
    TEST_ASSERT_EQUAL(ACT_MENU_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::MENU_DESKTOP, a.arg);
    TEST_ASSERT_EQUAL(240 - XPCore::kMenuDeskW, a.x);
    TEST_ASSERT_EQUAL(214 - XPCore::menuH(XPCore::MENU_DESKTOP), a.y);
    a = rightClick(s, 40, 20, 0);                                  // an icon: its menu (P-2026-11-29.34)
    TEST_ASSERT_EQUAL(ACT_MENU_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::MENU_ICON_PROG, a.arg);
    TEST_ASSERT_EQUAL(s.icons[0].prog, a.prog);
    // A taskbar button -> its window's menu rising from the button; minimized -> Khoi phuc lit.
    s.bar.prog[0] = XPCore::PROG_WEATHER;
    a = rightClick(s, XPCore::buttonX(0) + 5, 225, 1u << XPCore::PROG_WEATHER);
    TEST_ASSERT_EQUAL(XPCore::MENU_WINDOW, a.arg);
    TEST_ASSERT_EQUAL(XPCore::PROG_WEATHER, a.prog);
    TEST_ASSERT_TRUE(a.min);
    TEST_ASSERT_EQUAL(213 - XPCore::menuH(XPCore::MENU_WINDOW), a.y);
    // The menu up: items by row (separators 7, items 17 from y + 2).
    Scene m = deskScene();
    m.menu = XPCore::MENU_WINDOW;
    m.menuX = 50; m.menuY = 50; m.menuProg = XPCore::PROG_WEATHER; m.menuMin = true;
    a = leftClick(m, 60, 50 + 2 + 8, false);                                // Khoi phuc (lit: minimized)
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_WEATHER, a.prog);
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(m, 60, 50 + 2 + 17 + 8, false).kind);   // Di chuyen: dim
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(m, 60, 50 + 2 + 3 * 17 + 8, false).kind); // Thu nho: dim when minimized
    a = leftClick(m, 60, 50 + 2 + 5 * 17 + 7 + 8, false);                   // Dong
    TEST_ASSERT_EQUAL(ACT_CLOSE, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_WEATHER, a.prog);
    TEST_ASSERT_EQUAL(ACT_MENU_CLOSE, leftClick(m, 10, 10, false).kind);   // outside: closes
    Scene d = deskScene();
    d.menu = XPCore::MENU_DESKTOP;
    d.menuX = 20; d.menuY = 20;
    TEST_ASSERT_EQUAL(ACT_MENU_CLOSE, leftClick(d, 30, 20 + 2 + 17 + 8, false).kind);   // Lam moi
    a = leftClick(d, 30, 20 + 2 + 6 * 17 + 3 * 7 - 8, false);                           // Thuoc tinh
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_DISPLAY, a.prog);
    bool inside = false;
    TEST_ASSERT_EQUAL(-1, menuItemAt(XPCore::MENU_DESKTOP, 20, 20, 30, 20 + 2 + 2 * 17 + 3, inside));   // separator
    TEST_ASSERT_TRUE(inside);
}

void test_input_keys() {
    using namespace InputCore;
    KeyPress k; k.seq = 7; k.mods = MOD_ALT; k.key = KEY_TAB;
    uint8_t b[kKeyLen];
    encodeKey(k, b);
    KeyPress r;
    TEST_ASSERT_TRUE(parseKey(b, kKeyLen, r));
    TEST_ASSERT_EQUAL(KEY_TAB, r.key);
    TEST_ASSERT_EQUAL(MOD_ALT, r.mods);
    Scene s = deskScene();
    TEST_ASSERT_EQUAL(ACT_START, keyAction(s, KEY_WIN, 0, false).kind);
    TEST_ASSERT_EQUAL(ACT_TURNOFF_BOX, keyAction(s, KEY_F4, MOD_ALT, false).kind);     // XP: Alt+F4 on the desktop
    {
        Action a = keyAction(s, KEY_TAB, MOD_ALT, false);
        TEST_ASSERT_EQUAL(ACT_ALTTAB, a.kind);
        TEST_ASSERT_EQUAL(1, a.arg);
        TEST_ASSERT_EQUAL(-1, keyAction(s, KEY_TAB, MOD_ALT | MOD_SHIFT, false).arg);
        TEST_ASSERT_EQUAL(ACT_ALTTAB_CANCEL, keyAction(s, KEY_ESC, 0, true).kind);
    }
    TEST_ASSERT_EQUAL(XPCore::PROG_TASKMGR, keyAction(s, KEY_DELETE, MOD_CTRL | MOD_ALT, false).prog);
    // Desktop arrows select, the Recycle Bin too; Enter opens.
    Action a = keyAction(s, KEY_DOWN, 0, false);
    TEST_ASSERT_EQUAL(ACT_SELECT, a.kind);
    TEST_ASSERT_EQUAL(XPCore::kDeskDocs, a.prog);               // P-2026-11-29.44: the first icon
    s.sel = XPCore::kDeskComputer;
    a = keyAction(s, KEY_ENTER, 0, false);
    TEST_ASSERT_EQUAL(XPCore::PROG_EXPLORER, a.prog);
    TEST_ASSERT_EQUAL(kPlaceComputer, a.arg);
    s.sel = XPCore::PROG_CODEX;
    TEST_ASSERT_EQUAL(XPCore::kDeskTrash, keyAction(s, KEY_DOWN, 0, false).prog);
    s.sel = XPCore::kDeskTrash;
    a = keyAction(s, KEY_ENTER, 0, false);
    TEST_ASSERT_EQUAL(XPCore::PROG_EXPLORER, a.prog);
    TEST_ASSERT_EQUAL(kPlaceTrash, a.arg);
    // A window: Alt+F4 closes it.
    Scene w;
    w.caption = true;
    w.shown = XPCore::PROG_CLOCK;
    a = keyAction(w, KEY_F4, MOD_ALT, false);
    TEST_ASSERT_EQUAL(ACT_CLOSE, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLOCK, a.prog);
    // A window menu: arrows skip dim items, wrap; Enter chooses; Esc closes.
    Scene m = deskScene();
    m.menu = XPCore::MENU_WINDOW;
    m.menuProg = XPCore::PROG_CLOCK;
    a = keyAction(m, KEY_DOWN, 0, false);
    TEST_ASSERT_EQUAL(ACT_HOVER, a.kind);
    TEST_ASSERT_EQUAL(3, a.arg);                     // Thu nho (Khoi phuc dim: not minimized)
    m.hover = 3;
    TEST_ASSERT_EQUAL(5, keyAction(m, KEY_DOWN, 0, false).arg);   // Dong
    m.hover = 5;
    TEST_ASSERT_EQUAL(3, keyAction(m, KEY_DOWN, 0, false).arg);   // wraps
    TEST_ASSERT_EQUAL(3, keyAction(m, KEY_UP, 0, false).arg);
    TEST_ASSERT_EQUAL(ACT_CLOSE, keyAction(m, KEY_ENTER, 0, false).kind);
    TEST_ASSERT_EQUAL(ACT_MENU_CLOSE, keyAction(m, KEY_ESC, 0, false).kind);
    // Start: arrows walk the rows, Enter = a click on the row.
    Scene st = deskScene();
    st.menu = XPCore::MENU_START;
    PointerCore::startLayout(startIn("agent,weather,clock"), st.start);
    TEST_ASSERT_EQUAL(0, keyAction(st, KEY_DOWN, 0, false).arg);
    st.hover = 0;
    a = keyAction(st, KEY_ENTER, 0, false);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_CLAUDE, a.prog);
    // Tat may tinh: Enter with nothing lit = Tat (XP's default); Esc = Huy.
    Scene t;
    t.menu = XPCore::MENU_TURNOFF;
    TEST_ASSERT_EQUAL(ACT_POWER_OFF, keyAction(t, KEY_ENTER, 0, false).kind);
    TEST_ASSERT_EQUAL(ACT_TURNOFF_CLOSE, keyAction(t, KEY_ESC, 0, false).kind);
}

// L-11: Tắt máy tính's shade covers the taskbar; closing it redraws the taskbar whole.
void test_turnoff_shade_redraws_taskbar() {
    TEST_ASSERT_TRUE(XPCore::shadesTaskbar(XPCore::MENU_TURNOFF));
    TEST_ASSERT_FALSE(XPCore::shadesTaskbar(XPCore::MENU_START));
    TEST_ASSERT_FALSE(XPCore::shadesTaskbar(XPCore::MENU_DESKTOP));
    TEST_ASSERT_FALSE(XPCore::shadesTaskbar(XPCore::MENU_NONE));
}

// Stage 4: Ngay va Gio, Do min and Thoi tiet's tabs on the device.
void test_input_inside_windows() {
    using namespace InputCore;
    Scene w;
    w.caption = true;
    w.shown = XPCore::PROG_WEATHER;
    TEST_ASSERT_EQUAL(XPCore::PROG_FORECAST, leftClick(w, 90, 33, false).prog);
    TEST_ASSERT_EQUAL(XPCore::PROG_WEATHER, leftClick(w, 30, 33, false).prog);
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(w, 100, 100, false).kind);
    w.shown = XPCore::PROG_MINES;
    Action a = leftClick(w, 60, 70, false);
    TEST_ASSERT_EQUAL(ACT_INSIDE, a.kind);
    TEST_ASSERT_EQUAL(0, a.arg);
    a = rightClick(w, 60, 70, 0);
    TEST_ASSERT_EQUAL(ACT_INSIDE, a.kind);
    TEST_ASSERT_EQUAL(1, a.arg);                                // a flag, not a menu
    TEST_ASSERT_EQUAL(ACT_MENU_OPEN, rightClick(w, 60, 10, 0).kind);   // the title bar: the window menu
    w.shown = XPCore::PROG_CLOCK;
    TEST_ASSERT_EQUAL(ACT_INSIDE, leftClick(w, 30, 33, false).kind);
    TEST_ASSERT_EQUAL(ACT_NONE, rightClick(w, 30, 100, 0).kind);
    w.shown = XPCore::PROG_CALC;                                 // stage 5: the device's too
    TEST_ASSERT_EQUAL(ACT_INSIDE, leftClick(w, 30, 100, false).kind);
}

void test_clock_on_device() {
    using namespace ClockCore;
    View v;
    // Tabs.
    Hit h = hitAt(v, 100, 33, 2026, 11);
    TEST_ASSERT_EQUAL(HIT_TAB, h.kind);
    TEST_ASSERT_EQUAL(1, h.value);
    // Nov 2026 starts on a Sunday: Monday-first grid, the 1st in the 7th cell.
    h = hitAt(v, 13 + 16 * 6 + 2, 98 + 2, 2026, 11);
    TEST_ASSERT_EQUAL(HIT_DAY, h.kind);
    TEST_ASSERT_EQUAL(1, h.value);
    TEST_ASSERT_EQUAL(HIT_NONE, hitAt(v, 13 + 2, 98 + 2, 2026, 11).kind);   // Monday 26 Oct: not this month
    bool sync = false;
    int zone = -1;
    View d = apply(v, h, 2026, 11, 8, sync, zone);
    TEST_ASSERT_EQUAL(2026, d.year);
    TEST_ASSERT_EQUAL(11, d.month);
    TEST_ASSERT_EQUAL(1, d.day);
    // Year up / down, kept 1970..2099; a new year drops the chosen day.
    View y = apply(d, hitAt(d, 120, 62, 2026, 11), 2026, 11, 8, sync, zone);
    TEST_ASSERT_EQUAL(2027, y.year);
    TEST_ASSERT_EQUAL(0, y.day);
    // The month list opens on the month in view, a row picks it.
    View l = apply(v, hitAt(v, 30, 66, 2026, 11), 2026, 11, 8, sync, zone);
    TEST_ASSERT_EQUAL(LIST_MONTH, l.list);
    TEST_ASSERT_EQUAL(3, l.top);                                  // Nov = row 10 → top 6? clamped to 12 - 9 = 3
    h = hitAt(l, 30, 78 + 1 + 13 * 0 + 3, 2026, 11);
    TEST_ASSERT_EQUAL(HIT_PICK_MONTH, h.kind);
    TEST_ASSERT_EQUAL(4, h.value);                                // top 3 → April
    View p = apply(l, h, 2026, 11, 8, sync, zone);
    TEST_ASSERT_EQUAL(4, p.month);
    TEST_ASSERT_EQUAL(LIST_NONE, p.list);
    TEST_ASSERT_EQUAL(HIT_CLOSE_LIST, hitAt(l, 200, 200, 2026, 11).kind);
    // Múi giờ: the list, a zone picked; Internet: Cập nhật ngay.
    View z; z.tab = TAB_ZONE;
    View zl = apply(z, hitAt(z, 100, 55, 2026, 11), 2026, 11, 8, sync, zone);
    TEST_ASSERT_EQUAL(LIST_ZONE, zl.list);
    apply(zl, hitAt(zl, 100, 68 + 1 + 3, 2026, 11), 2026, 11, 8, sync, zone);
    TEST_ASSERT_EQUAL(zl.top, zone);
    View n; n.tab = TAB_NET;
    apply(n, hitAt(n, 150, 105, 2026, 11), 2026, 11, 8, sync, zone);
    TEST_ASSERT_TRUE(sync);
    TEST_ASSERT_EQUAL(29, daysIn(2028, 2));
    TEST_ASSERT_EQUAL(28, daysIn(2100, 2));
}

void test_mines_on_device() {
    using namespace Mines;
    uint32_t seed = 12345;
    auto rnd = [&seed](int n) { seed = seed * 1103515245u + 12345u; return (int)((seed >> 16) % (uint32_t)n); };
    Game g;
    reveal(g, 40, 1000, rnd);
    TEST_ASSERT_EQUAL(ST_PLAYING, g.status);
    TEST_ASSERT_FALSE(g.mines.has(40));                         // the first click never hits a mine
    TEST_ASSERT_EQUAL(kMines, g.mines.count());
    TEST_ASSERT_TRUE(g.opened.has(40));
    View v = viewOf(g, 4000);
    TEST_ASSERT_EQUAL(3, v.secs);
    TEST_ASSERT_TRUE(v.run);
    TEST_ASSERT_EQUAL(FACE_SMILE, v.face);
    // A flag on a closed cell; left on a flag does nothing; the count goes down.
    int closed = -1;
    for (int i = 0; i < kCells; i++) if (!g.opened.has(i)) { closed = i; break; }
    flag(g, closed);
    TEST_ASSERT_EQUAL('F', viewOf(g, 4000).cell[closed]);
    TEST_ASSERT_EQUAL(kMines - 1, viewOf(g, 4000).left);
    reveal(g, closed, 4000, rnd);
    TEST_ASSERT_FALSE(g.opened.has(closed));
    flag(g, closed);
    // Clicking a mine loses: X on it, the other mines shown, dead face, the clock stops.
    int mine = -1;
    for (int i = 0; i < kCells; i++) if (g.mines.has(i)) { mine = i; break; }
    reveal(g, mine, 9000, rnd);
    TEST_ASSERT_EQUAL(ST_LOST, g.status);
    v = viewOf(g, 20000);
    TEST_ASSERT_EQUAL('X', v.cell[mine]);
    TEST_ASSERT_EQUAL(FACE_DEAD, v.face);
    TEST_ASSERT_FALSE(v.run);
    TEST_ASSERT_EQUAL(8, v.secs);
    // Opening every safe cell wins: all mines flagged, 0 left, cool face.
    Game w;
    reveal(w, 0, 0, rnd);
    for (int i = 0; i < kCells; i++) if (!w.mines.has(i)) reveal(w, i, 5000, rnd);
    TEST_ASSERT_EQUAL(ST_WON, w.status);
    v = viewOf(w, 6000);
    TEST_ASSERT_EQUAL(0, v.left);
    TEST_ASSERT_EQUAL(FACE_COOL, v.face);
    TEST_ASSERT_TRUE(faceAt(110, 44));
}

// Stage 5: the 4 XP programs worked out on the device.
// Keys as on the Calculator: digits . + - * / = % s(qrt) i(1/x) n(+/-) b(ack) e(CE) c(C) M(S) R(MR) P(M+) X(MC).
static const char* calcShows(const char* keys) {
    using namespace CalcCore;
    static State st;
    st = State();
    for (const char* k = keys; *k; k++) {
        int key = -1;
        switch (*k) {
            case '7': key = 1; break; case '8': key = 2; break; case '9': key = 3; break;
            case '4': key = 7; break; case '5': key = 8; break; case '6': key = 9; break;
            case '1': key = 13; break; case '2': key = 14; break; case '3': key = 15; break;
            case '0': key = 19; break; case '.': key = 21; break;
            case '/': key = 4; break; case '*': key = 10; break; case '-': key = 16; break; case '+': key = 22; break;
            case '=': key = 23; break; case '%': key = 11; break; case 's': key = 5; break; case 'i': key = 17; break;
            case 'n': key = 20; break; case 'b': key = KEY_BACK; break; case 'e': key = KEY_CE; break;
            case 'c': key = KEY_C; break; case 'M': key = 12; break; case 'R': key = 6; break; case 'P': key = 18; break;
            case 'X': key = 0; break; default: break;
        }
        if (key >= 0) press(st, key);
    }
    static View v;
    v = viewOf(st, KEY_NONE);
    return v.error ? "ERR" : v.display;
}

void test_calc_on_device() {
    TEST_ASSERT_EQUAL_STRING("0.", calcShows(""));
    TEST_ASSERT_EQUAL_STRING("12.", calcShows("12"));
    TEST_ASSERT_EQUAL_STRING("1.5", calcShows("1.5"));
    TEST_ASSERT_EQUAL_STRING("7.", calcShows("007"));
    TEST_ASSERT_EQUAL_STRING("5.", calcShows("2+3*"));
    TEST_ASSERT_EQUAL_STRING("20.", calcShows("2+3*4="));
    TEST_ASSERT_EQUAL_STRING("80.", calcShows("2+3*4=="));
    TEST_ASSERT_EQUAL_STRING("4.", calcShows("10-3=="));
    TEST_ASSERT_EQUAL_STRING("10.", calcShows("5+="));
    TEST_ASSERT_EQUAL_STRING("4.", calcShows("6+-2="));
    TEST_ASSERT_EQUAL_STRING("5.", calcShows("50+10%"));
    TEST_ASSERT_EQUAL_STRING("55.", calcShows("50+10%="));
    TEST_ASSERT_EQUAL_STRING("3.", calcShows("9s"));
    TEST_ASSERT_EQUAL_STRING("0.25", calcShows("4i"));
    TEST_ASSERT_EQUAL_STRING("-5.", calcShows("5n"));
    TEST_ASSERT_EQUAL_STRING("5.", calcShows("2+9s="));
    TEST_ASSERT_EQUAL_STRING("ERR", calcShows("1/0="));
    TEST_ASSERT_EQUAL_STRING("0.", calcShows("1/0=e"));
    TEST_ASSERT_EQUAL_STRING("12.", calcShows("123b"));
    TEST_ASSERT_EQUAL_STRING("8.", calcShows("5+7e3="));
    TEST_ASSERT_EQUAL_STRING("9.", calcShows("7Mc2+R="));
    TEST_ASSERT_EQUAL_STRING("0.33333333333333", calcShows("1/3="));
    TEST_ASSERT_EQUAL_STRING("0.3", calcShows(".1+.2="));
    TEST_ASSERT_TRUE(strlen(calcShows("99999999*99999999=")) <= 16);
    TEST_ASSERT_TRUE(strlen(calcShows("1234567890123456789")) <= 16);
}

void test_xp_programs_on_device() {
    // Trình quản lý tác vụ.
    Perf::Hit t = Perf::hitAt(100, 52, 0, 2);                 // P-2026-11-29.36: tabs y 44–59
    TEST_ASSERT_EQUAL(Perf::HIT_TAB, t.kind);
    TEST_ASSERT_EQUAL(1, t.value);
    TEST_ASSERT_EQUAL(1, Perf::hitAt(100, 82 + 18 + 5, 0, 2).value);
    TEST_ASSERT_EQUAL(-1, Perf::hitAt(100, 140, 0, 2).value);
    TEST_ASSERT_EQUAL(Perf::HIT_END, Perf::hitAt(50, 170, 0, 2).kind);
    TEST_ASSERT_EQUAL(Perf::HIT_SWITCH, Perf::hitAt(200, 170, 0, 2).kind);
    TEST_ASSERT_EQUAL(Perf::HIT_NONE, Perf::hitAt(50, 170, 1, 2).kind);
    {   // Thuộc tính màn hình.
    using namespace DisplayCore;
    Saved sv{2, 0, 80, true, true};
    View d;
    TEST_ASSERT_EQUAL(HIT_WALL, hitAt(d, sv, true, 120, 70).kind);
    TEST_ASSERT_EQUAL(HIT_NONE, hitAt(d, sv, false, 120, 100).kind);       // no photo: 2 rows
    TEST_ASSERT_EQUAL(HIT_NONE, hitAt(d, sv, true, 180, 195).kind);        // Áp dụng: nothing changed
    d = edit(d, sv, hitAt(d, sv, true, 120, 85));
    TEST_ASSERT_EQUAL(1, d.wall);
    TEST_ASSERT_EQUAL(HIT_APPLY, hitAt(d, sv, true, 180, 195).kind);
    View s1; s1.tab = TAB_SAVER;
    s1 = edit(s1, sv, hitAt(s1, sv, true, 150, 68));
    TEST_ASSERT_TRUE(s1.list);
    View picked = edit(s1, sv, hitAt(s1, sv, true, 150, 115));
    TEST_ASSERT_EQUAL(2, picked.saver);
    TEST_ASSERT_FALSE(picked.list);
    TEST_ASSERT_EQUAL(HIT_CLOSE_LIST, hitAt(s1, sv, true, 30, 190).kind);  // OK under the list: only closes it
    View c; c.tab = TAB_SETTINGS;
    TEST_ASSERT_EQUAL(50, edit(c, sv, hitAt(c, sv, true, 73, 145)).bright);
    TEST_ASSERT_EQUAL(5, brightAt(14));
    TEST_ASSERT_EQUAL(0, edit(c, sv, hitAt(c, sv, true, 170, 162)).invert);
    }
    {   // Explorer.
    using namespace ExplorerCore;
    ExplorerCore::View e;
    TEST_ASSERT_EQUAL(HIT_OPEN_DOCS, ExplorerCore::hitAt(e, 100, 150, 8, 0).kind);   // P-.44: Tài liệu của tôi row
    TEST_ASSERT_EQUAL(HIT_NONE, ExplorerCore::hitAt(e, 40, 50, 8, 0).kind);           // Quay lại: no history
    TEST_ASSERT_EQUAL(HIT_NONE, ExplorerCore::hitAt(e, 120, 50, 8, 0).kind);          // Lên: Máy tính is the top
    e.place = PLACE_PHOTOS;
    TEST_ASSERT_EQUAL(HIT_UP, ExplorerCore::hitAt(e, 120, 50, 10, 0).kind);
    TEST_ASSERT_EQUAL(1, ExplorerCore::hitAt(e, 100, 80, 10, 0).value);                // 3 a row
    e.top = 1;
    TEST_ASSERT_EQUAL(7, ExplorerCore::hitAt(e, 100, 150, 10, 0).value);
    TEST_ASSERT_EQUAL(-1, ExplorerCore::hitAt(e, 180, 150, 8, 0).value);
    ExplorerCore::View m; m.place = PLACE_PHOTOS;
    m = move(m, 0, 1, 10);
    TEST_ASSERT_EQUAL(0, m.sel);
    m = move(move(m, 0, 1, 10), 0, 1, 10);
    TEST_ASSERT_EQUAL(6, m.sel);
    TEST_ASSERT_EQUAL(2, m.top);                                // the selected row is the one shown whole
    ExplorerCore::View tr; tr.place = PLACE_TRASH;
    TEST_ASSERT_EQUAL(HIT_NONE, ExplorerCore::hitAt(tr, 180, 75, 0, 2).kind);   // Khôi phục needs a row
    tr.sel = 1;
    TEST_ASSERT_EQUAL(HIT_RESTORE, ExplorerCore::hitAt(tr, 180, 75, 0, 2).kind);
    TEST_ASSERT_EQUAL(HIT_EMPTY, ExplorerCore::hitAt(tr, 50, 75, 0, 2).kind);
    TEST_ASSERT_EQUAL(1, ExplorerCore::hitAt(tr, 50, 130, 0, 2).value);          // rows from y 110
    tr.confirm = CONFIRM_EMPTY;
    TEST_ASSERT_EQUAL(HIT_YES, ExplorerCore::hitAt(tr, 80, 140, 0, 2).kind);
    TEST_ASSERT_EQUAL(HIT_NO, ExplorerCore::hitAt(tr, 150, 140, 0, 2).kind);
    }
    {   // Input: the inside of these windows and their keys go to the device.
    using namespace InputCore;
    Scene w;
    w.caption = true;
    w.shown = XPCore::PROG_CALC;
    TEST_ASSERT_EQUAL(ACT_INSIDE, leftClick(w, 30, 100, false).kind);
    Action k = keyAction(w, KEY_ENTER, 0, false);
    TEST_ASSERT_EQUAL(ACT_INSIDE_KEY, k.kind);
    TEST_ASSERT_EQUAL(KEY_ENTER, k.arg);
    TEST_ASSERT_EQUAL(ACT_CLOSE, keyAction(w, KEY_F4, MOD_ALT, false).kind);    // Alt+F4 still closes it
    w.shown = XPCore::PROG_EXPLORER;
    TEST_ASSERT_TRUE(leftClick(w, 100, 130, true).dbl);
    }
}

// XP's taskbar menu: right click on the taskbar's empty part; Trinh quan ly tac vu, Hien man nen.
void test_taskbar_menu() {
    using namespace InputCore;
    Scene s = deskScene();
    Action a = rightClick(s, 150, 225, 0);                      // between the buttons and the tray
    TEST_ASSERT_EQUAL(ACT_MENU_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::MENU_TASKBAR, a.arg);
    TEST_ASSERT_EQUAL(214 - 161, a.y);                          // opens upwards from the click, kept above the taskbar
    TEST_ASSERT_EQUAL(161, XPCore::menuH(XPCore::MENU_TASKBAR));
    TEST_ASSERT_EQUAL(177, XPCore::menuW(XPCore::MENU_TASKBAR));
    TEST_ASSERT_TRUE(a.x + XPCore::menuW(XPCore::MENU_TASKBAR) <= 240);
    TEST_ASSERT_EQUAL(ACT_NONE, rightClick(s, 20, 225, 0).kind);     // the start button: no menu
    Scene m = deskScene();
    m.menu = XPCore::MENU_TASKBAR;
    m.menuX = 70; m.menuY = 86;
    // Rows: Thanh cong cu (dim), sep, 3 x Xep cua so (dim), Hien man nen, sep, Trinh quan ly tac vu, sep, Khoa, Thuoc tinh (dim).
    const int y0 = 86 + XPCore::kMenuPad;
    a = leftClick(m, 100, y0 + 8, false);                          // P-2026-11-29.40: Thanh công cụ ▸ opens
    TEST_ASSERT_EQUAL(ACT_DROP_HOVER, a.kind);
    TEST_ASSERT_EQUAL(Drop::M_BAR_TOOLBARS, a.x);
    TEST_ASSERT_EQUAL(ACT_NONE, leftClick(m, 100, y0 + 17 + 7 + 8, false).kind);           // Xếp chồng: dim
    a = leftClick(m, 100, y0 + 17 + 7 + 3 * 17 + 8, false);
    TEST_ASSERT_EQUAL(ACT_SHOW_DESKTOP, a.kind);
    a = leftClick(m, 100, y0 + 5 * 17 + 2 * 7 + 8, false);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_TASKMGR, a.prog);
    // Keys: Down from nothing lights Thanh công cụ (usable since P-.40), then Hien man nen, Trinh quan ly tac vu.
    TEST_ASSERT_EQUAL(0, keyAction(m, KEY_DOWN, 0, false).arg);
    m.hover = 0;
    TEST_ASSERT_EQUAL(4, keyAction(m, KEY_DOWN, 0, false).arg);
    m.hover = 4;
    TEST_ASSERT_EQUAL(5, keyAction(m, KEY_DOWN, 0, false).arg);
    m.hover = 5;
    TEST_ASSERT_EQUAL(XPCore::PROG_TASKMGR, keyAction(m, KEY_ENTER, 0, false).prog);
}

void test_explorer_core() {
    using namespace ExplorerCore;
    char b[48];
    shownName("s3.jpg", b, sizeof(b));  TEST_ASSERT_EQUAL_STRING("mau3.jpg", b);
    shownName("p12.jpg", b, sizeof(b)); TEST_ASSERT_EQUAL_STRING("p12.jpg", b);
    sizeText(0, b, sizeof(b));          TEST_ASSERT_EQUAL_STRING("0 KB", b);
    sizeText(1, b, sizeof(b));          TEST_ASSERT_EQUAL_STRING("1 KB", b);
    sizeText(32768, b, sizeof(b));      TEST_ASSERT_EQUAL_STRING("32 KB", b);
    driveText(412 * 1024 + 300, 1024 * 1024, b, sizeof(b));
    TEST_ASSERT_EQUAL_STRING("trống 412 KB / 1 MB", b);
    TEST_ASSERT_EQUAL(72, driveUsedW(1024 * 1024 * 2 / 5, 1024 * 1024));     // 60 % used of 120 px
    TEST_ASSERT_EQUAL(0, driveUsedW(5, 0));
    objectsText(8, 214 * 1024, true, b, sizeof(b));  TEST_ASSERT_EQUAL_STRING("8 đối tượng · 214 KB", b);
    objectsText(0, 0, true, b, sizeof(b));            TEST_ASSERT_EQUAL_STRING("0 đối tượng", b);
    objectsText(3, 0, false, b, sizeof(b));           TEST_ASSERT_EQUAL_STRING("3 đối tượng", b);
    int x, y;   // P-2026-11-29.36: 3 a row, cells 70 × 72 from (6, 68)
    TEST_ASSERT_TRUE(thumbCell(2, 0, x, y));   TEST_ASSERT_EQUAL(146, x); TEST_ASSERT_EQUAL(68, y);
    TEST_ASSERT_TRUE(thumbCell(4, 0, x, y));   TEST_ASSERT_EQUAL(76, x);  TEST_ASSERT_EQUAL(140, y);
    TEST_ASSERT_FALSE(thumbCell(6, 0, x, y));                    // third row: scrolled off
    TEST_ASSERT_TRUE(thumbCell(6, 1, x, y));   TEST_ASSERT_EQUAL(140, y);
    TEST_ASSERT_FALSE(thumbCell(0, 1, x, y));
    // Scroll bar (222, 64, 16×132): 8 photos = 3 rows, the thumb 50 tall in the track y 80…179.
    TEST_ASSERT_EQUAL(2, maxTop(8));
    TEST_ASSERT_EQUAL(0, maxTop(3));
    TEST_ASSERT_EQUAL(80, scrollThumb(8, 0).y);  TEST_ASSERT_EQUAL(50, scrollThumb(8, 0).h);
    TEST_ASSERT_EQUAL(130, scrollThumb(8, 2).y);
    View p; p.place = PLACE_PHOTOS;
    TEST_ASSERT_EQUAL(HIT_SCROLL, hitAt(p, 227, 70, 8, 0).kind);
    TEST_ASSERT_EQUAL(-1, hitAt(p, 227, 70, 8, 0).value);
    TEST_ASSERT_EQUAL(1, hitAt(p, 227, 185, 8, 0).value);
    TEST_ASSERT_EQUAL(2, hitAt(p, 227, 150, 8, 0).value);       // the track under the thumb: a page
    TEST_ASSERT_EQUAL(HIT_NONE, hitAt(p, 227, 100, 8, 0).kind);  // the thumb itself
    p = scroll(p, 2, 8);  TEST_ASSERT_EQUAL(1, p.top);
    p = scroll(scroll(p, 1, 8), 1, 8);  TEST_ASSERT_EQUAL(2, p.top);   // stops at the last row
    p = scroll(p, -1, 8); TEST_ASSERT_EQUAL(1, p.top);
    // XP's Standard Buttons: Quay lại / Tiến remember 4 places each, Lên → Máy tính.
    View h;
    h.sel = 3;
    h = go(h, PLACE_PHOTOS);
    TEST_ASSERT_EQUAL(PLACE_PHOTOS, h.place);
    TEST_ASSERT_EQUAL(-1, h.sel);
    TEST_ASSERT_EQUAL(1, h.nBack);
    TEST_ASSERT_EQUAL(HIT_BACK, hitAt(h, 40, 50, 8, 0).kind);
    TEST_ASSERT_EQUAL(HIT_NONE, hitAt(h, 100, 50, 8, 0).kind);  // Tiến: nothing yet
    h = goBack(h);
    TEST_ASSERT_EQUAL(PLACE_COMPUTER, h.place);
    TEST_ASSERT_EQUAL(0, h.nBack);
    TEST_ASSERT_EQUAL(1, h.nFwd);
    TEST_ASSERT_EQUAL(HIT_FORWARD, hitAt(h, 100, 50, 8, 0).kind);
    h = goForward(h);
    TEST_ASSERT_EQUAL(PLACE_PHOTOS, h.place);
    TEST_ASSERT_EQUAL(0, h.nFwd);
    h = goBack(h);
    h = go(h, PLACE_TRASH);                                      // a new place forgets Tiến
    TEST_ASSERT_EQUAL(0, h.nFwd);
    h = goUp(h);
    TEST_ASSERT_EQUAL(PLACE_COMPUTER, h.place);
    TEST_ASSERT_EQUAL(2, h.nBack);
    TEST_ASSERT_EQUAL(PLACE_COMPUTER, goUp(h).place);
    TEST_ASSERT_EQUAL(2, goUp(h).nBack);                         // Lên at the top: nothing
    TEST_ASSERT_EQUAL(2, go(h, PLACE_COMPUTER).nBack);           // the same place: nothing
    for (int i = 0; i < 6; i++) h = go(h, i % 2 ? PLACE_COMPUTER : PLACE_PHOTOS);
    TEST_ASSERT_EQUAL(kHistory, h.nBack);                        // only the last 4
    // P-2026-11-29.37: ▾ Quay lại (80, 42, 12×20) / Xem ▾ (142, 42, 28×20); Ảnh của tôi as Chi tiết.
    TEST_ASSERT_EQUAL(HIT_BACK_DROP, hitAt(h, 85, 50, 8, 0).kind);
    TEST_ASSERT_EQUAL(HIT_BACK, hitAt(h, 40, 50, 8, 0).kind);
    TEST_ASSERT_EQUAL(HIT_VIEW_DROP, hitAt(h, 150, 50, 8, 0).kind);
    View d; d.place = PLACE_PHOTOS; d.details = true;
    TEST_ASSERT_EQUAL(2, hitAt(d, 50, 84 + 2 * 18 + 5, 8, 0).value);   // rows 18 from y 84
    TEST_ASSERT_EQUAL(HIT_NONE, hitAt(d, 50, 70, 8, 0).kind);          // the header
    TEST_ASSERT_EQUAL(-1, hitAt(d, 220, 90, 8, 0).value);              // ▲ of the bar (217, 84)
    TEST_ASSERT_EQUAL(2, maxTopDetails(8));
    d = scroll(d, 2, 8);  TEST_ASSERT_EQUAL(2, d.top);                   // a page = 6, kept ≤ 2
    d.top = 0;
    d = move(d, 0, 1, 8); TEST_ASSERT_EQUAL(0, d.sel);
    for (int i = 0; i < 6; i++) d = move(d, 0, 1, 8);
    TEST_ASSERT_EQUAL(6, d.sel); TEST_ASSERT_EQUAL(1, d.top);            // the 7th row: one down
    TEST_ASSERT_EQUAL(6, move(d, 1, 0, 8).sel);                          // ← → nothing in Chi tiết
    TEST_ASSERT_TRUE(go(d, PLACE_TRASH).details);                        // kept while the window is open
    deletedText(0, 0, 0, 0, 1, 1, b, sizeof(b));               TEST_ASSERT_EQUAL_STRING("--", b);
    deletedText(1, 5, 5, 14 * 60 + 2, 28, 11, b, sizeof(b));   TEST_ASSERT_EQUAL_STRING("14:02", b);
    deletedText(1, 4, 5, 14 * 60 + 2, 27, 11, b, sizeof(b));   TEST_ASSERT_EQUAL_STRING("27/11", b);
    TEST_ASSERT_TRUE(in(kNoBtn, 130, 140));
    TEST_ASSERT_FALSE(in(kYesBtn, 130, 140));
}

// ── P-2026-11-29.45: Chạy... and Kết quả tìm kiếm ──
void test_utf8_fold() {
    char o[64];
    Utf8::fold("Dò Mìn", o, sizeof(o));
    TEST_ASSERT_EQUAL_STRING("do min", o);
    Utf8::fold("Máy tính bỏ túi", o, sizeof(o));
    TEST_ASSERT_EQUAL_STRING("may tinh bo tui", o);
    Utf8::fold("ĐƯỜNG ỞỄỴ", o, sizeof(o));
    TEST_ASSERT_EQUAL_STRING("duong oey", o);
    Utf8::fold("Trợ giúp", o, sizeof(o));
    TEST_ASSERT_EQUAL_STRING("tro giup", o);
    Utf8::fold("abc", o, 3);                                              // cut to the buffer
    TEST_ASSERT_EQUAL_STRING("ab", o);
    TEST_ASSERT_EQUAL(6, (int)Utf8::chars("dò mìn"));
}

void test_textfield() {
    using namespace TextField;
    Field f;
    set(f, "calc", true);
    TEST_ASSERT_TRUE(f.all);
    TEST_ASSERT_TRUE(insert(f, "d", 1));                                  // typing replaces the selection
    TEST_ASSERT_EQUAL_STRING("d", f.s);
    TEST_ASSERT_FALSE(f.all);
    insert(f, "\xC3\xB2 m", 4);                                           // "ò m"
    TEST_ASSERT_EQUAL_STRING("dò m", f.s);
    TEST_ASSERT_EQUAL(4, chars(f));
    TEST_ASSERT_EQUAL(28, caretX(f));                                     // 4 letters × 7 px (XPRunTyping caret x 75)
    TEST_ASSERT_TRUE(left(f));
    TEST_ASSERT_TRUE(left(f));
    TEST_ASSERT_TRUE(backspace(f));                                       // drops "ò" (2 bytes)
    TEST_ASSERT_EQUAL_STRING("d m", f.s);
    TEST_ASSERT_TRUE(del(f));
    TEST_ASSERT_EQUAL_STRING("dm", f.s);
    TEST_ASSERT_TRUE(right(f));
    TEST_ASSERT_FALSE(right(f));
    set(f, "abc", true);
    TEST_ASSERT_TRUE(left(f));                                            // XP: the selection goes, caret at the start
    TEST_ASSERT_FALSE(f.all);
    TEST_ASSERT_EQUAL(0, f.cur);
    set(f, "abc", true);
    TEST_ASSERT_TRUE(backspace(f));                                       // the selection cleared
    TEST_ASSERT_EQUAL(0, f.len);
    // ≤ 32 letters; the view scrolls so the caret shows.
    clear(f);
    for (int i = 0; i < 40; i++) insert(f, "\xE1\xBB\x87", 3);          // "ệ"
    TEST_ASSERT_EQUAL(32, chars(f));
    TEST_ASSERT_EQUAL(96, f.len);
    scroll(f, 22);
    TEST_ASSERT_EQUAL(10, f.off);
    int a, b;
    shown(f, 22, a, b);
    TEST_ASSERT_EQUAL(30, a);
    TEST_ASSERT_EQUAL(96, b);
    clickAt(f, 3 * 7 + 2);                                                // the caret goes to the 13th letter
    TEST_ASSERT_EQUAL(13, charsBefore(f, f.cur));
}

void test_run_history() {
    using namespace RunCore;
    Box b;
    readHistory(b, "calc\r\ndò mìn\n\nnotepad\n");
    TEST_ASSERT_EQUAL(3, b.nh);
    TEST_ASSERT_EQUAL_STRING("dò mìn", b.hist[1]);
    remember(b, "Dò Mìn");                                                // once, on top (no case, no marks)
    TEST_ASSERT_EQUAL(3, b.nh);
    TEST_ASSERT_EQUAL_STRING("Dò Mìn", b.hist[0]);
    TEST_ASSERT_EQUAL_STRING("calc", b.hist[1]);
    remember(b, "a"); remember(b, "b"); remember(b, "c");                // ≤ 5, the oldest goes
    TEST_ASSERT_EQUAL(5, b.nh);
    TEST_ASSERT_EQUAL_STRING("c", b.hist[0]);
    TEST_ASSERT_EQUAL_STRING("calc", b.hist[4]);
    char out[600];
    historyText(b, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("c\nb\na\nDò Mìn\ncalc\n", out);
    open(b);                                                              // the last command, selected (XP)
    TEST_ASSERT_EQUAL_STRING("c", b.f.s);
    TEST_ASSERT_TRUE(b.f.all);
    TEST_ASSERT_EQUAL(-1, b.list);
}

void test_run_box() {
    using namespace RunCore;
    Box b;
    readHistory(b, "dò mìn\ncalc\ndesk.cpl\n");
    open(b);
    TEST_ASSERT_EQUAL(DO_FIELD, text(b, "d", 1));                         // the list: commands starting with "d"
    TEST_ASSERT_EQUAL(0, b.list);
    TEST_ASSERT_EQUAL(0, b.lit);
    TEST_ASSERT_EQUAL(2, rowCount(b));
    TEST_ASSERT_EQUAL(4 + 32, listH(b));
    text(b, "\xC3\xB2", 2);                                               // "dò" → only "dò mìn" (no marks: "do")
    TEST_ASSERT_EQUAL(1, rowCount(b));
    TEST_ASSERT_EQUAL(H_ROW + 0, hitAt(b, 100, 146));
    TEST_ASSERT_EQUAL(DO_RUN, key(b, K_ENTER, false));                    // Enter picks the lit row and runs it
    TEST_ASSERT_EQUAL_STRING("dò mìn", b.f.s);
    TEST_ASSERT_EQUAL(-1, b.list);
    TEST_ASSERT_EQUAL(DO_FIELD, click(b, 215, 130));                      // ▾ = the whole history
    TEST_ASSERT_EQUAL(1, b.list);
    TEST_ASSERT_EQUAL(3, rowCount(b));
    TEST_ASSERT_EQUAL(DO_FIELD, key(b, K_DOWN, false));
    TEST_ASSERT_EQUAL(1, b.lit);
    TEST_ASSERT_EQUAL(DO_FIELD, key(b, K_ESC, false));                    // Esc: the list first…
    TEST_ASSERT_EQUAL(-1, b.list);
    TEST_ASSERT_EQUAL(DO_CLOSE, key(b, K_ESC, false));                    // …then the box
    TEST_ASSERT_EQUAL(DO_CLOSE, click(b, 120, 160));                      // Hủy
    TEST_ASSERT_EQUAL(DO_CLOSE, click(b, 220, 58));                       // ×
    TEST_ASSERT_EQUAL(DO_NONE, click(b, 190, 160));                       // Duyệt... (dim)
    TEST_ASSERT_EQUAL(DO_RUN, click(b, 70, 160));                         // OK
    TextField::clear(b.f);
    TEST_ASSERT_EQUAL(DO_NONE, click(b, 70, 160));                        // OK with nothing typed: dim (XP)
    TEST_ASSERT_EQUAL(H_NONE, hitAt(b, 120, 20));
    b.err = true;                                                         // the error box: only its OK / × / keys
    TEST_ASSERT_EQUAL(DO_NONE, click(b, 30, 160));
    TEST_ASSERT_EQUAL(DO_ERR_CLOSE, click(b, 110, 150));
    TEST_ASSERT_EQUAL(DO_ERR_CLOSE, key(b, K_ESC, false));
    TEST_ASSERT_EQUAL(DO_NONE, text(b, "x", 1));
    TextField::set(b.f, "winmin", false);
    errClosed(b);
    TEST_ASSERT_FALSE(b.err);
    TEST_ASSERT_TRUE(b.f.all);                                            // back with the text selected
    TEST_ASSERT_EQUAL(DO_CLOSE, key(b, K_F4, true));                      // Alt+F4
}

void test_run_commands() {
    using namespace RunCore;
    char q[64];
    Target t{-1, -1};
    normalize("  Dò Mìn ", q, sizeof(q));
    TEST_ASSERT_EQUAL_STRING("do min", q);
    TEST_ASSERT_TRUE(lookup(q, t));
    TEST_ASSERT_EQUAL(XPCore::PROG_MINES, t.prog);
    normalize("CALC", q, sizeof(q));
    TEST_ASSERT_TRUE(lookup(q, t));
    TEST_ASSERT_EQUAL(XPCore::PROG_CALC, t.prog);
    TEST_ASSERT_TRUE(lookup("explorer", t));
    TEST_ASSERT_EQUAL(XPCore::PROG_EXPLORER, t.prog);
    TEST_ASSERT_EQUAL(0, t.arg);                                          // Máy tính
    TEST_ASSERT_TRUE(lookup("desk.cpl", t));
    TEST_ASSERT_EQUAL(XPCore::PROG_DISPLAY, t.prog);
    TEST_ASSERT_TRUE(lookup("timedate.cpl", t));
    TEST_ASSERT_EQUAL(XPCore::PROG_CLOCK, t.prog);
    TEST_ASSERT_TRUE(lookup("appwiz.cpl", t));
    TEST_ASSERT_EQUAL(XPCore::PROG_ADDREMOVE, t.prog);
    TEST_ASSERT_TRUE(lookup("tro giup", t));
    TEST_ASSERT_EQUAL(XPCore::PROG_HELP, t.prog);
    TEST_ASSERT_FALSE(lookup("winmin", t));
    char o[64];
    cut("winmin", 10, o, sizeof(o));
    TEST_ASSERT_EQUAL_STRING("winmin", o);
    cut("một hai ba bốn năm", 10, o, sizeof(o));                          // 10 letters + "..."
    TEST_ASSERT_EQUAL_STRING("một hai ba...", o);
}

void test_search_core() {
    using namespace SearchCore;
    State s;
    reset(s);
    TEST_ASSERT_TRUE(matches("mau1.jpg", "MAU"));
    TEST_ASSERT_TRUE(matches("Máy tính bỏ túi", "tinh"));                 // a part, no marks
    TEST_ASSERT_FALSE(matches("p3.jpg", "hoadon"));
    TEST_ASSERT_TRUE(matches("p3.jpg", ""));                              // empty: everything (XP)
    begin(s);
    for (int i = 0; i < 30; i++) add(s, K_PHOTO, (uint8_t)i, "p.jpg");
    TEST_ASSERT_EQUAL(kMaxHits, s.n);                                     // full: the rest dropped
    TEST_ASSERT_TRUE(scrolls(s));
    TEST_ASSERT_EQUAL(H_FIELD, hitAt(s, 20, 48));
    TEST_ASSERT_EQUAL(H_FIND, hitAt(s, 200, 50));
    TEST_ASSERT_EQUAL(H_ROW + 1, hitAt(s, 60, 83 + 18 + 4));
    TEST_ASSERT_EQUAL(H_SB_DOWN, hitAt(s, 220, 190));
    TEST_ASSERT_EQUAL(DO_LIST, click(s, 60, 90, false));                  // a row: selected, the list has the focus
    TEST_ASSERT_EQUAL(0, s.sel);
    TEST_ASSERT_TRUE(s.list);
    TEST_ASSERT_EQUAL(DO_OPEN, click(s, 60, 90, true));                   // double click opens
    for (int i = 0; i < 7; i++) key(s, 5);                                // ↓ ×7: the list scrolls with it
    TEST_ASSERT_EQUAL(7, s.sel);
    TEST_ASSERT_EQUAL(2, s.top);
    TEST_ASSERT_EQUAL(DO_OPEN, key(s, 2));                                // Enter in the list = open
    TEST_ASSERT_EQUAL(DO_LIST, key(s, 1));                                // Tab: back to the field
    TEST_ASSERT_FALSE(s.list);
    TEST_ASSERT_EQUAL(DO_FIND, key(s, 2));                                // Enter in the field = Tìm
    TEST_ASSERT_EQUAL(DO_FIELD, text(s, "ma", 2));
    TEST_ASSERT_EQUAL_STRING("ma", s.f.s);
    TEST_ASSERT_EQUAL(DO_FIELD, key(s, 10));                              // Backspace
    TEST_ASSERT_EQUAL_STRING("m", s.f.s);
}

void test_input_run_box() {
    using namespace InputCore;
    TEST_ASSERT_EQUAL(6, kStage);                                         // typed text goes somewhere now
    Scene s;
    s.desktop = true;
    s.run = true;
    Action a = leftClick(s, 70, 160, false);                              // the box takes the click
    TEST_ASSERT_EQUAL(ACT_RUN, a.kind);
    TEST_ASSERT_EQUAL(70, a.x);
    TEST_ASSERT_EQUAL(ACT_RUN, leftClick(s, 30, 20, false).kind);         // outside it too (main.cpp: nothing)
    TEST_ASSERT_EQUAL(ACT_START, leftClick(s, 20, 225, false).kind);      // the taskbar still works
    s.runListB = 223;                                                     // its list over the taskbar
    TEST_ASSERT_EQUAL(ACT_RUN, leftClick(s, 100, 218, false).kind);
    TEST_ASSERT_EQUAL(ACT_NONE, rightClick(s, 100, 100, 0).kind);
    a = keyAction(s, KEY_BACKSPACE, 0, false);
    TEST_ASSERT_EQUAL(ACT_RUN_KEY, a.kind);
    TEST_ASSERT_EQUAL(KEY_BACKSPACE, a.arg);
    TEST_ASSERT_EQUAL(ACT_START, keyAction(s, KEY_WIN, 0, false).kind);   // Windows still opens Start
    TEST_ASSERT_EQUAL(CursorCore::SHAPE_HAND, shapeAt(s, 70, 160));       // OK
    TEST_ASSERT_EQUAL(CursorCore::SHAPE_ARROW, shapeAt(s, 100, 128));     // the field
    // Start › Tìm kiếm / Chạy...
    Scene t;
    t.desktop = true;
    t.menu = XPCore::MENU_START;
    PointerCore::StartInputs si;
    si.in = XPCore::installedOf("agent,weather,clock", true);
    PointerCore::startLayout(si, t.start);
    TEST_ASSERT_EQUAL(ACT_RUN_BOX, leftClick(t, 190, 170, false).kind);
    a = leftClick(t, 190, 148, false);
    TEST_ASSERT_EQUAL(ACT_OPEN, a.kind);
    TEST_ASSERT_EQUAL(XPCore::PROG_SEARCH, a.prog);
    // Kết quả tìm kiếm is the device's: clicks and keys go to it.
    Scene w;
    w.caption = true;
    w.shown = XPCore::PROG_SEARCH;
    TEST_ASSERT_EQUAL(ACT_INSIDE, leftClick(w, 100, 100, false).kind);
    TEST_ASSERT_EQUAL(ACT_INSIDE_KEY, keyAction(w, KEY_ENTER, 0, false).kind);
}

// ── P-2026-11-29.46: Windows Media Player ──
void test_media_list_and_text() {
    using namespace MediaCore;
    static State s;
    reset(s);
    TEST_ASSERT_EQUAL(80, s.vol);
    TEST_ASSERT_EQUAL(-1, s.cur);
    TEST_ASSERT_EQUAL(3, parseList(s, "3\t296\tBiển Nha Trang\r\n7\t72\tMèo con\n\nbad line\n9\t760\tSinh nhật bé\n"));
    TEST_ASSERT_EQUAL(7, s.items[1].id);
    TEST_ASSERT_EQUAL(760, s.items[2].secs);
    TEST_ASSERT_EQUAL_STRING("Biển Nha Trang", s.items[0].title);
    TEST_ASSERT_EQUAL(2, indexOf(s, 9));
    char t[32];
    clock(83000, t, sizeof(t));
    TEST_ASSERT_EQUAL_STRING("01:23", t);
    clock(3723000, t, sizeof(t));
    TEST_ASSERT_EQUAL_STRING("1:02:03", t);
    s.play = ST_PLAYING; s.posMs = 83000; s.durMs = 296000;
    timeText(s, t, sizeof(t));
    TEST_ASSERT_EQUAL_STRING("01:23 / 04:56", t);
    s.play = ST_STOPPED;
    timeText(s, t, sizeof(t));
    TEST_ASSERT_EQUAL_STRING("00:00 / 04:56", t);                       // XPWMPStopped
    cut("Biển Nha Trang", 9, t, sizeof(t));
    TEST_ASSERT_EQUAL_STRING("Biển N...", t);                           // playlist: > 9 → 6 + "..."
    cut("Đà Lạt", 9, t, sizeof(t));
    TEST_ASSERT_EQUAL_STRING("Đà Lạt", t);
    TEST_ASSERT_EQUAL(ST_PLAYING, stateOf("play"));
    TEST_ASSERT_EQUAL(ST_PAUSED, stateOf("pause"));
    TEST_ASSERT_EQUAL(ST_BUFFER, stateOf("buffer"));
    TEST_ASSERT_EQUAL(ST_ENDED, stateOf("end"));
    TEST_ASSERT_EQUAL(ST_ERROR, stateOf("error"));
    TEST_ASSERT_EQUAL(ST_STOPPED, stateOf("stop"));
    s.play = ST_BUFFER; s.buffer = 45;
    statusText(s, t, sizeof(t));
    TEST_ASSERT_EQUAL_STRING("Đang đệm: 45%", t);
}

void test_media_clicks_keys() {
    using namespace MediaCore;
    static State s;
    reset(s);
    parseList(s, "3\t296\tA\n7\t72\tB\n9\t760\tC\n");
    s.pane = PANE_LIBRARY;
    TEST_ASSERT_EQUAL(H_ROW + 1, hitAt(s, 50, 83 + 18 + 5));
    TEST_ASSERT_EQUAL(DO_LIST, click(s, 50, 105, false).what);           // a row: chosen
    TEST_ASSERT_EQUAL(1, s.sel);
    Act a = click(s, 50, 105, true);                                    // double click: play it
    TEST_ASSERT_EQUAL(DO_PLAY, a.what);
    TEST_ASSERT_EQUAL(1, a.arg);
    TEST_ASSERT_EQUAL(DO_PANE, click(s, 190, 50, false).what);           // Đang phát
    TEST_ASSERT_EQUAL(PANE_NOW, s.pane);
    s.cur = 1; s.play = ST_PLAYING; s.durMs = 296000; s.posMs = 83000;
    TEST_ASSERT_EQUAL(68, seekThumbX(s));                               // XPWMPPlaying: thumb x 68
    TEST_ASSERT_EQUAL(DO_TOGGLE, click(s, 15, 200, false).what);         // Tạm dừng
    a = click(s, 7 + 219 / 2, 183, false);                              // the seek bar: half way (109 / 219 px)
    TEST_ASSERT_EQUAL(DO_SEEK, a.what);
    TEST_ASSERT_EQUAL(296000 * 109 / 219, (int)a.ms);
    TEST_ASSERT_EQUAL(DO_STOP, click(s, 44, 200, false).what);
    a = click(s, 88, 200, false);                                       // Sau
    TEST_ASSERT_EQUAL(DO_PLAY, a.what);
    TEST_ASSERT_EQUAL(2, a.arg);
    s.cur = 2;
    TEST_ASSERT_EQUAL(2, click(s, 88, 200, false).arg);                 // the last: stays (no Lặp lại)
    s.loop = true;
    TEST_ASSERT_EQUAL(0, click(s, 88, 200, false).arg);                 // Lặp lại: wraps
    TEST_ASSERT_EQUAL(DO_FULL, click(s, 60, 80, true).what);            // double click on the picture
    TEST_ASSERT_EQUAL(DO_VOL, click(s, 152, 200, false).what);          // the speaker: mute
    TEST_ASSERT_TRUE(s.mute);
    TEST_ASSERT_EQUAL(DO_VOL, click(s, 164 + 61, 200, false).what);     // the volume: full, unmuted
    TEST_ASSERT_EQUAL(100, s.vol);
    TEST_ASSERT_FALSE(s.mute);
    // keys: ← → 10 s, ↑ ↓ volume, Alt+Enter full screen, Esc out of it
    s.cur = 1; s.posMs = 5000;
    a = key(s, 6, false);
    TEST_ASSERT_EQUAL(DO_SEEK, a.what);
    TEST_ASSERT_EQUAL(0, (int)a.ms);
    TEST_ASSERT_EQUAL(15000, (int)key(s, 7, false).ms);
    TEST_ASSERT_EQUAL(DO_VOL, key(s, 5, false).what);
    TEST_ASSERT_EQUAL(90, s.vol);
    TEST_ASSERT_EQUAL(DO_FULL, key(s, 2, true).what);
    s.full = true;
    TEST_ASSERT_EQUAL(H_FULL_PLAY, hitAt(s, 15, 225));
    TEST_ASSERT_EQUAL(DO_FULL, key(s, 3, false).what);
    s.full = false;
    // boxes: only their buttons
    s.box = BOX_NOPHONE;
    TEST_ASSERT_EQUAL(DO_RETRY, click(s, 90, 170, false).what);
    TEST_ASSERT_EQUAL(DO_BOX_CLOSE, click(s, 150, 170, false).what);
    TEST_ASSERT_EQUAL(DO_NONE, click(s, 15, 200, false).what);
    TEST_ASSERT_EQUAL(DO_RETRY, key(s, 2, false).what);                  // Enter = Thử lại (the default)
    TEST_ASSERT_EQUAL(DO_BOX_CLOSE, key(s, 3, false).what);              // Esc = OK
}

void test_media_wiring() {
    using namespace XPCore;
    TEST_ASSERT_EQUAL(PROG_MEDIA, progOf("Media"));
    TEST_ASSERT_EQUAL_STRING("Windows Media Player", frameOf("Media").title);
    TEST_ASSERT_EQUAL(BTN_NO_BAR, buttonFor("MediaFull"));
    TEST_ASSERT_TRUE(installed(installedOf("agent,fun", false), PROG_MEDIA));   // Giải trí (bạn chốt)
    TEST_ASSERT_FALSE(installed(installedOf("agent", false), PROG_MEDIA));
    TEST_ASSERT_EQUAL(3, PointerCore::folderItems(PointerCore::F_ACCESSORIES));
    TEST_ASSERT_EQUAL(PROG_MEDIA, PointerCore::folderProg(PointerCore::F_ACCESSORIES, 2));
    RunCore::Target t{-1, -1};
    TEST_ASSERT_TRUE(RunCore::lookup("wmplayer", t));
    TEST_ASSERT_EQUAL(PROG_MEDIA, t.prog);
    // Explorer › Tài liệu của tôi: Ảnh · Video · Ghi chú; Video của tôi lists the app's videos
    using namespace ExplorerCore;
    View v;
    v.place = PLACE_DOCS;
    TEST_ASSERT_EQUAL(1, hitAt(v, 60, 125, 0, 0).value);
    TEST_ASSERT_EQUAL(2, hitAt(v, 60, 160, 0, 0).value);
    v.place = PLACE_VIDEOS;
    TEST_ASSERT_EQUAL(1, hitAt(v, 60, 85 + 18 + 3, 5, 0).value);
    TEST_ASSERT_EQUAL(-1, hitAt(v, 60, 85 + 18 * 5 + 3, 5, 0).value);
    TEST_ASSERT_EQUAL(PLACE_DOCS, goUp(v).place);
    // menus: Phát shows Phát (not Tạm dừng) when nothing plays; Âm lượng ▸ opens its sub-menu
    Drop::Ctx c{};
    c.wmpAny = true;
    const Drop::Built b = Drop::build(Drop::M_WMP_PLAY, c);
    TEST_ASSERT_EQUAL(Drop::L_PLAY, b.label[0]);
    TEST_ASSERT_EQUAL(Drop::M_WMP_VOL, Drop::subOf(b, 5));
    TEST_ASSERT_EQUAL(Drop::M_WMP_FILE, Drop::barMenuAt(PROG_MEDIA, 8, 30));
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_setup_qr_payload_is_open_wifi);
    RUN_TEST(test_setup_qr_payload_escapes_and_refuses_overflow);
    RUN_TEST(test_setup_qr_encodes_v3_with_finders);
    RUN_TEST(test_claude_limits_drive_windows_and_ignore_codenames);
    RUN_TEST(test_claude_flat_fallback_uses_allowlist_only);
    RUN_TEST(test_claude_unrecognised_shape_is_rejected);
    RUN_TEST(test_codex_primary_plus_additional_limit_tag);
    RUN_TEST(test_codex_missing_primary_is_rejected);
    RUN_TEST(test_iso8601_variants);
    RUN_TEST(test_backoff_steps_and_cap);
    RUN_TEST(test_auth_latch_needs_two_consecutive);
    RUN_TEST(test_silent_failures_before_surfacing);
    RUN_TEST(test_retry_after_seconds_date_and_cap);
    RUN_TEST(test_history_slot_tag_rejects_previous_lap);
    RUN_TEST(test_history_last_reading);
    RUN_TEST(test_pace_empty_before_reset);
    RUN_TEST(test_pace_lasts_until_reset);
    RUN_TEST(test_pace_stops_at_window_reset_and_needs_span);
    RUN_TEST(test_trend_sums_drops_and_skips_resets);
    RUN_TEST(test_markup_403_blocks_but_never_latches_auth);
    RUN_TEST(test_jwt_exp_decode);
    RUN_TEST(test_cred_derivation_order);
    RUN_TEST(test_cred_meta_labels);
    RUN_TEST(test_notice_rate_limit);
    RUN_TEST(test_claude_grants_found_under_any_key);
    RUN_TEST(test_claude_without_grants_has_no_resets);
    RUN_TEST(test_codex_reset_credits);
    RUN_TEST(test_attention_upsert_updates_in_place);
    RUN_TEST(test_attention_order_and_eviction);
    RUN_TEST(test_attention_expire_and_clear);
    RUN_TEST(test_attention_holds_screen);
    RUN_TEST(test_attention_hook_mapping);
    RUN_TEST(test_codex_stop_is_a_delayed_your_turn);
    RUN_TEST(test_attention_json_legacy_and_new);
    RUN_TEST(test_night_window_wraps_and_disables);
    RUN_TEST(test_night_brightness);
    RUN_TEST(test_utf8_never_splits_a_letter);
    RUN_TEST(test_utf8_case_mapping_vietnamese);
    RUN_TEST(test_short_duration_units);
    RUN_TEST(test_countdown_units);
    RUN_TEST(test_clock_ampm_vietnamese);
    RUN_TEST(test_taskbar_buttons_and_badge);
    RUN_TEST(test_taskbar_state_looks);
    RUN_TEST(test_xp_progress_blocks_and_marquee);
    RUN_TEST(test_tray_weather_and_balloon);
    RUN_TEST(test_window_open_zoom_and_frame);
    RUN_TEST(test_tls_heap_gate);
    RUN_TEST(test_calendar_and_saver);
    RUN_TEST(test_projects_follow_hook_events);
    RUN_TEST(test_projects_order_idle_and_eviction);
    RUN_TEST(test_projects_sessions_merge_per_project);
    RUN_TEST(test_projects_stale_wait_released);
    RUN_TEST(test_projects_from_pushed_cards);
    RUN_TEST(test_skill_filter_and_default);
    RUN_TEST(test_taskbar_buttons_follow_enabled_skills);
    RUN_TEST(test_windows_adopt_and_prune);
    RUN_TEST(test_desk_icons_follow_skills);
    RUN_TEST(test_menu_geometry);
    RUN_TEST(test_clock_props_core);
    RUN_TEST(test_photo_jpeg_header_check);
    RUN_TEST(test_photo_names_order_and_rotation);
    RUN_TEST(test_photo_sample_names);
    RUN_TEST(test_photo_room_limits);
    RUN_TEST(test_wallpaper_header_and_fallback);
    RUN_TEST(test_control_prev_and_pause);
    RUN_TEST(test_control_screen_off_wake);
    RUN_TEST(test_clawd_work_timing);
    RUN_TEST(test_cursor_glyphs_and_packets);
    RUN_TEST(test_cursor_box_clipped);
    RUN_TEST(test_power_button_states);
    RUN_TEST(test_power_restart);
    RUN_TEST(test_pointer_start_menu);
    RUN_TEST(test_start_recent_and_full_sub_menu);
    RUN_TEST(test_start_folders_click);
    RUN_TEST(test_file_menus);
    RUN_TEST(test_shift_tab);
    RUN_TEST(test_start_keys);
    RUN_TEST(test_cpl_addremove);
    RUN_TEST(test_cpl_dialogs);
    RUN_TEST(test_icon_menus);
    RUN_TEST(test_logoff_logon);
    RUN_TEST(test_photo_viewer);
    RUN_TEST(test_menu_bar);
    RUN_TEST(test_sol_deal_and_rules);
    RUN_TEST(test_sol_clicks_and_score);
    RUN_TEST(test_sol_win_stuck_geometry);
    RUN_TEST(test_note_wrap_scroll);
    RUN_TEST(test_desk_icons_fun);
    RUN_TEST(test_explorer_docs_net);
    RUN_TEST(test_netstat);
    RUN_TEST(test_text_datagram);
    RUN_TEST(test_utf8_fold);
    RUN_TEST(test_textfield);
    RUN_TEST(test_run_history);
    RUN_TEST(test_run_box);
    RUN_TEST(test_run_commands);
    RUN_TEST(test_search_core);
    RUN_TEST(test_input_run_box);
    RUN_TEST(test_media_list_and_text);
    RUN_TEST(test_media_clicks_keys);
    RUN_TEST(test_media_wiring);
    RUN_TEST(test_mines_view);
    RUN_TEST(test_pointer_turnoff_and_hot);
    RUN_TEST(test_menu_hover_same_menu);
    RUN_TEST(test_perf_core);
    RUN_TEST(test_new_programs);
    RUN_TEST(test_alttab_geometry);
    RUN_TEST(test_display_props_core);
    RUN_TEST(test_calc_core);
    RUN_TEST(test_explorer_core);
    RUN_TEST(test_drop_menus);
    RUN_TEST(test_props);
    RUN_TEST(test_freecell);
    RUN_TEST(test_help);
    RUN_TEST(test_wall_stretch);
    RUN_TEST(test_input_mouse_packets);
    RUN_TEST(test_input_double_click);
    RUN_TEST(test_input_desktop_and_taskbar);
    RUN_TEST(test_input_caption_start_turnoff);
    RUN_TEST(test_windows_z_order);
    RUN_TEST(test_input_context_menus);
    RUN_TEST(test_input_keys);
    RUN_TEST(test_turnoff_shade_redraws_taskbar);
    RUN_TEST(test_input_inside_windows);
    RUN_TEST(test_clock_on_device);
    RUN_TEST(test_mines_on_device);
    RUN_TEST(test_calc_on_device);
    RUN_TEST(test_xp_programs_on_device);
    RUN_TEST(test_taskbar_menu);
    return UNITY_END();
}

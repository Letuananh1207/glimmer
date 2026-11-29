#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// All persisted settings. Loaded from /config.json on LittleFS, fall back to defaults.
struct Settings {
    String   wifiSSID;
    String   wifiPass;
    String   claudeKey;        // sk-ant-sid02-...
    String   codexToken;       // Bearer
    String   codexDeviceId;    // UUID
    String   codexModelLabel;  // user-set status bar label, e.g. "GPT-5"
    uint32_t refreshMin    = 5;
    uint32_t channelSec    = 8;
    uint8_t  brightness    = 80;     // 0-100
    int16_t  tzMinutes     = 0;      // signed offset from UTC in minutes, -720..+840.
                                     // Allows 30/45-minute timezones (India +330, Nepal +345).
    bool     showClaude    = true;
    bool     showCodex     = true;
    bool     showHome      = true;
    bool     showClock     = true;
    bool     showForecast  = true;
    bool     showAiDash    = true;
    bool     showInfo      = true;
    bool     showTrend     = true;
    bool     showAgents    = true;   // the Agents list channel (approval cards are separate)
    bool     idleDim       = true;   // dim to 15 % after 15 min without agent activity
    bool     showStatus    = false;  // vendor status pages (2 extra TLS calls / 15 min)
    bool     autoRotate    = true;
    bool     claudeWeeklyHero = false;
    bool     codexWeeklyHero  = false;
    bool     clock24h      = true;
    // Display polarity for this panel — keep true for SmallTV-Ultra ST7789.
    bool     invertDisplay = true;
    uint8_t  wallpaperMode = 2;      // Wallpaper::Mode — 0 (Không) one colour, 1 Đồi xanh, 2 your photo (P-2026-11-28.30),
                                     // 3 a photo of Ảnh của tôi in the middle (P-2026-11-29.39, Đặt làm hình nền)
    String   wallpaperPhoto;         // mode 3: its file in /photos ("p3.jpg", "s2.jpg")
    bool     trayClock     = true;   // P-2026-11-29.39: Thuộc tính Thanh tác vụ › Hiện đồng hồ (the tray clock)
    uint8_t  deskSort      = 0;      // P-2026-11-29.40: desktop › Sắp xếp biểu tượng — 0 Loại (packs), 1 Tên
    bool     deskIcons     = true;   //   › ✓ Hiện biểu tượng
    bool     quickLaunch   = false;  //   taskbar › Thanh công cụ › ✓ Khởi chạy nhanh

    // Night window (local minutes past midnight; start == end disables).
    uint8_t  nightMode     = 0;      // Night::Mode — 0 none, 1 dim, 2 clock, 3 dark
    uint16_t nightStartMin = 22 * 60;
    uint16_t nightEndMin   = 7 * 60;
    uint8_t  nightBright   = 15;

    // Weather (Open-Meteo, no key needed)
    float    weatherLat    = 0.0f;
    float    weatherLon    = 0.0f;
    String   weatherPlace;            // place name of the location (from the app), e.g. "Hà Nội"
    bool     showWeather   = true;
    bool     useFahrenheit = false;

    // Personalization
    String   userName;                // shown on the greeting splash + clock

    // Agents (push / MCP / hooks)
    bool     pinApprovals   = true;  // approvals/questions hold the screen until answered
    uint16_t approvalTtlMin = 30;    // safety expiry when no clearing hook event arrives
    bool     agentDoneCards = false; // short "DONE" card when an agent finishes
    bool     agentNightShow = false; // at night: false = strip only, true = interrupt

    // Push API auth (also used for MCP)
    String   apiToken;                // bearer token for /push and /mcp

    // Enabled skills = taskbar buttons, comma-separated in Skill::kAll order (skill_core.h); at least one.
    String   skillsOn       = "agent,weather,clock";
};

namespace Storage {
    void     begin();           // mounts LittleFS
    Settings load();
    bool     save(const Settings& s);
    // Validate a full config.json body and atomically replace the stored one.
    bool     importRaw(const String& json);
    void     factoryReset();

    // POSIX TZ string for the fixed offset ("UTC-5:30" for +05:30) and apply it.
    void     applyTimezone(const Settings& s);
}

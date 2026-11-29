// glimmer — main orchestrator.
//
// Architecture:
//   core/    hardware + I/O (display, wifi, time, storage, web, OTA)
//   data/    external API clients (claude, codex, weather, status) + history
//   channels/ self-contained renderers, registered in kChannels[]
//
// Adding a channel = drop one .cpp into src/channels/ + add a row to kChannels[].
//
// Fetching is a staggered job scheduler, not a blocking "refresh all": each
// loop pass starts at most one job, jobs are spaced ≥ 3 s apart, and a TLS job
// only starts when the heap clears FetchPolicy::tlsHeapOk (L-4). The web
// server, channel ticks and Wi-Fi checks keep running between jobs.

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <time.h>

#include "config.h"
#include "host.h"
#include "theme.h"
#include "display.h"
#include "storage.h"
#include "web.h"
#include "api.h"
#include "weather.h"
#include "history.h"
#include "vendor_status.h"
#include "channel.h"
#include "night_core.h"
#include "chrome.h"
#include "attention.h"
#include "skill_core.h"
#include "xp.h"
#include "taskbar.h"
#include "photos.h"
#include "wallpaper.h"
#include "control_core.h"
#include "xp_menu.h"
#include "xp_about.h"
#include "props_core.h"
#include "freecell_core.h"
#include "help_core.h"
#include "netstat_core.h"
#include "help_pages.h"
#include "xp_start.h"
#include "xp_turnoff.h"
#include "pointer_core.h"
#include "mines_core.h"
#include "clock_core.h"
#include "perf_core.h"
#include "display_core.h"
#include "calc_core.h"
#include "explorer_core.h"
#include "cpl_core.h"
#include "sol_core.h"
#include "note_core.h"
#include "notes.h"
#include "trash.h"
#include "xp_alttab.h"
#include "run_core.h"
#include "search_core.h"
#include "xp_run.h"
#include "media_core.h"
#include "media_net.h"
#include <LittleFS.h>
#include <new>
#include "cursor.h"
#include <coredecls.h>

// ── Channel registry — declared in their own .cpp files ─────────────────────
extern bool chClaudeEnabled(const ChannelCtx&);  extern void chClaudeDraw(const ChannelCtx&);
extern bool chCodexEnabled (const ChannelCtx&);  extern void chCodexDraw (const ChannelCtx&);
extern bool chClockEnabled (const ChannelCtx&);  extern void chClockDraw (const ChannelCtx&);
extern bool chInfoEnabled  (const ChannelCtx&);  extern void chInfoDraw  (const ChannelCtx&);
extern bool chWeatherEnabled (const ChannelCtx&); extern void chWeatherDraw (const ChannelCtx&);
extern bool chAttentionEnabled(const ChannelCtx&); extern void chAttentionDraw(const ChannelCtx&);
extern bool chAgentsEnabled  (const ChannelCtx&); extern void chAgentsDraw  (const ChannelCtx&);
extern bool chHomeEnabled    (const ChannelCtx&); extern void chHomeDraw    (const ChannelCtx&);
extern bool chAiDashEnabled  (const ChannelCtx&); extern void chAiDashDraw  (const ChannelCtx&);
extern bool chForecastEnabled(const ChannelCtx&); extern void chForecastDraw(const ChannelCtx&);
extern bool chTrendEnabled   (const ChannelCtx&); extern void chTrendDraw   (const ChannelCtx&);
extern bool chNightEnabled   (const ChannelCtx&); extern void chNightDraw   (const ChannelCtx&);
extern bool chSetupEnabled   (const ChannelCtx&); extern void chSetupDraw   (const ChannelCtx&);
extern bool chPhotoEnabled   (const ChannelCtx&); extern void chPhotoDraw   (const ChannelCtx&);
extern bool chPhotoEmpty();
extern void chPhotoStep(int dir);              // the next draw() moves to the photo before (−1) / after (+1)
extern void chPhotoTick       (const ChannelCtx&);
// P-2026-11-29.36: the Picture Viewer's buttons / delete box, its slide show.
extern bool chPhotoPointer(int x, int y);
extern bool chPhotoRemote();
extern void chPhotoConfirm(bool up);
extern bool chPhotoConfirming();
extern void chPhotoPaused(bool p);
extern bool chPhotoIsPaused();
extern void chSlideBar(bool on);
extern void chSlideDraw(const ChannelCtx&);
extern bool chSlidePointer(int x, int y);
extern void chAttentionTick  (const ChannelCtx&);
extern void chAgentsTick     (const ChannelCtx&);
extern void chClockTick      (const ChannelCtx&);
extern void chHomeTick       (const ChannelCtx&);
extern void chClaudeTick     (const ChannelCtx&);
extern void chCodexTick      (const ChannelCtx&);
extern void chAiDashTick     (const ChannelCtx&);
extern void chWeatherTick    (const ChannelCtx&);
extern void chForecastTick   (const ChannelCtx&);
extern void chTrendTick      (const ChannelCtx&);
extern void chInfoTick       (const ChannelCtx&);
extern void chNightTick      (const ChannelCtx&);
extern bool chMinesEnabled   (const ChannelCtx&); extern void chMinesDraw   (const ChannelCtx&);
extern void chMinesTick      (const ChannelCtx&);
extern void chMinesSet(const Mines::View& v, bool onScreen);
// Trình quản lý tác vụ (P-2026-11-28.28).
extern bool chTaskMgrEnabled (const ChannelCtx&); extern void chTaskMgrDraw (const ChannelCtx&);
extern void chTaskMgrTick    (const ChannelCtx&);
extern bool chTaskMgrPointer (int x, int y);
// Thuộc tính màn hình (P-2026-11-28.30).
extern bool chDisplayEnabled (const ChannelCtx&); extern void chDisplayDraw (const ChannelCtx&);
extern bool chDisplaySet     (const DisplayCore::View& v, const Settings* set);
extern bool chDisplayPointer (int x, int y);
// Máy tính bỏ túi (P-2026-11-28.31, skill Giải trí).
extern bool chCalcEnabled    (const ChannelCtx&); extern void chCalcDraw    (const ChannelCtx&);
extern void chCalcSet        (const CalcCore::View& v);
extern bool chCalcPointer    (int x, int y);
// Máy tính / Ảnh của tôi / Thùng rác (P-2026-11-28.32).
extern bool chFreeCellEnabled(const ChannelCtx&); extern void chFreeCellDraw(const ChannelCtx&);   // P-.41
extern bool chFreeCellSet();
extern bool chFreeCellPointer(int x, int y);
extern bool chHelpEnabled(const ChannelCtx&); extern void chHelpDraw(const ChannelCtx&);   // P-2026-11-29.42
extern bool chNetStatEnabled(const ChannelCtx&); extern void chNetStatDraw(const ChannelCtx&);   // P-2026-11-29.44
extern void chNetStatTick(const ChannelCtx&);
extern bool chNetStatPointer(int x, int y);
extern bool chSearchEnabled(const ChannelCtx&); extern void chSearchDraw(const ChannelCtx&);   // P-2026-11-29.45
extern void chSearchField();
extern void chSearchList();
extern void chSearchCaret(bool on);
extern bool chSearchPointer(int x, int y);
extern void chMinesRelease();   // RAM 2026-11-29: Dò mìn's boards go when its window closes
extern bool chMediaEnabled(const ChannelCtx&); extern void chMediaDraw(const ChannelCtx&);   // P-2026-11-29.46
extern bool chMediaFullEnabled(const ChannelCtx&); extern void chMediaFullDraw(const ChannelCtx&);
extern void chMediaFrame(bool picture, bool status, bool seek, bool buttons, bool list);
extern void chMediaList();
extern bool chMediaPointer(int x, int y);
extern void chMediaFullFrame(bool bar);
extern void chMediaFullBar(bool on);
extern XPCore::Icon chExplorerPlaceIcon(uint8_t place);
extern void chHelpPage();
extern bool chHelpPointer(int x, int y);
extern bool chHelpOnLink(int x, int y);
extern int  chHelpHeight();
extern Help::Hit chHelpHit(int x, int y);
extern bool chPropsEnabled(const ChannelCtx&); extern void chPropsDraw(const ChannelCtx&);   // P-2026-11-29.39
extern bool chPropsPointer(int x, int y);
extern bool chExplorerEnabled(const ChannelCtx&); extern void chExplorerDraw(const ChannelCtx&);
extern bool chExplorerSet    (const ExplorerCore::View& v);
extern bool chExplorerPointer(int x, int y);
// Thêm / gỡ chương trình, Cài đặt, Vùng và ngôn ngữ, Thẻ agent (P-2026-11-29.34).
extern bool chCplEnabled     (const ChannelCtx&);
extern void chAddRemoveDraw  (const ChannelCtx&); extern void chControlDraw (const ChannelCtx&);
extern void chRegionDraw     (const ChannelCtx&); extern void chCardsDraw   (const ChannelCtx&);
extern bool chCplSet         (int p, const Settings* set);
extern bool chCplPointer     (int p, int x, int y);
// Xếp bài, Ghi chú (P-2026-11-29.35, skill Giải trí).
extern bool chSolEnabled     (const ChannelCtx&); extern void chSolDraw     (const ChannelCtx&);
extern void chSolTick        (const ChannelCtx&);
extern bool chSolSet         ();
extern bool chSolPointer     (int x, int y);
extern bool chNoteEnabled    (const ChannelCtx&); extern void chNoteDraw    (const ChannelCtx&);
extern void chNoteSet        ();
extern void chPhotoShowIndex (int i);
extern bool chAttentionNeedsYou();
extern bool chAttentionWakesScreen();

// P-2026-11-29.36: the Picture Viewer's slide show — its own screen while on; the bar shows while the mouse moves.
static bool g_slideOn = false, g_slideBar = false;
static uint32_t g_slideBarUntil = 0;
bool chSlideEnabled(const ChannelCtx&) { return g_slideOn; }

// P-2026-11-29.36: logged off (Start › Đăng xuất) — XP's welcome screen until the user tile is clicked.
static bool g_loggedOff = false;
static bool chLogOnEnabled(const ChannelCtx&) { return g_loggedOff; }
static void chLogOnDraw(const ChannelCtx&) { Display::drawLogOn(); }

// In flash (RAM 2026-11-29: −640 B): every member is a 32-bit pointer, read with aligned 32-bit loads (flash allows
// those; a byte / 16-bit member here would crash).
static const Channel kChannels[] PROGMEM = {
    //  name        enabled              draw                  tick           skill (nullptr = system)
    { "Attention",chAttentionEnabled,chAttentionDraw,chAttentionTick},
    { "Night",    chNightEnabled,    chNightDraw,    chNightTick    },
    { "Setup",    chSetupEnabled,    chSetupDraw,    nullptr,        "agent" },
    { "Home",     chHomeEnabled,     chHomeDraw,     chHomeTick,     "agent" },
    { "Agents",   chAgentsEnabled,   chAgentsDraw,   chAgentsTick,   "agent" },
    { "Claude",   chClaudeEnabled,   chClaudeDraw,   chClaudeTick,   "agent" },
    { "Codex",    chCodexEnabled,    chCodexDraw,    chCodexTick,    "agent" },
    { "AI",       chAiDashEnabled,   chAiDashDraw,   chAiDashTick,   "agent" },
    { "Trend",    chTrendEnabled,    chTrendDraw,    chTrendTick,    "agent" },
    { "Photo",    chPhotoEnabled,    chPhotoDraw,    chPhotoTick,        "photo" },
    { "Weather",  chWeatherEnabled,  chWeatherDraw,  chWeatherTick,  "weather" },
    { "Forecast", chForecastEnabled, chForecastDraw, chForecastTick, "weather" },
    { "Clock",    chClockEnabled,    chClockDraw,    chClockTick,    "clock" },
    { "Mines",    chMinesEnabled,    chMinesDraw,    chMinesTick,    "fun" },     // Dò mìn (P-2026-11-27.25)
    { "Calc",     chCalcEnabled,     chCalcDraw,     nullptr,        "fun" },     // Máy tính bỏ túi (P-2026-11-28.31)
    { "Info",     chInfoEnabled,     chInfoDraw,     chInfoTick     },
    { "TaskMgr",  chTaskMgrEnabled,  chTaskMgrDraw,  chTaskMgrTick  },     // P-2026-11-28.28 (system)
    { "Display",  chDisplayEnabled,  chDisplayDraw,  nullptr        },     // P-2026-11-28.30 (system)
    { "Explorer", chExplorerEnabled, chExplorerDraw, nullptr        },     // P-2026-11-28.32 (system)
    { "AddRemove",chCplEnabled,      chAddRemoveDraw,nullptr        },     // P-2026-11-29.34 (system)
    { "Control",  chCplEnabled,      chControlDraw,  nullptr        },
    { "Region",   chCplEnabled,      chRegionDraw,   nullptr        },
    { "AgentCards",chCplEnabled,     chCardsDraw,    nullptr        },
    { "Sol",      chSolEnabled,      chSolDraw,      chSolTick,      "fun" },     // Xếp bài (P-2026-11-29.35)
    { "Note",     chNoteEnabled,     chNoteDraw,     nullptr,        "fun" },     // Ghi chú
    { "Props",    chPropsEnabled,    chPropsDraw,    nullptr        },     // Thuộc tính (P-2026-11-29.39, system)
    { "FreeCell", chFreeCellEnabled, chFreeCellDraw, nullptr,        "fun" },     // FreeCell (P-2026-11-29.41)
    { "Help",     chHelpEnabled,     chHelpDraw,     nullptr        },     // Trợ giúp và hỗ trợ (P-2026-11-29.42)
    { "NetStatus", chNetStatEnabled, chNetStatDraw, chNetStatTick  },     // Trạng thái kết nối (P-2026-11-29.44)
    { "Search",   chSearchEnabled,   chSearchDraw,   nullptr        },     // Kết quả tìm kiếm (P-2026-11-29.45)
    { "Media",    chMediaEnabled,    chMediaDraw,    nullptr,        "fun" },     // Windows Media Player (P-.46)
    { "MediaFull",chMediaFullEnabled,chMediaFullDraw,nullptr,        "fun" },     //   its full screen (no taskbar)
    { "LogOn",    chLogOnEnabled,    chLogOnDraw,    nullptr        },     // P-2026-11-29.36 (system)
    { "Slideshow",chSlideEnabled,    chSlideDraw,    nullptr,        "photo" },   // P-2026-11-29.36
};
static constexpr int kChannelCount = sizeof(kChannels) / sizeof(kChannels[0]);

// ── Globals ──────────────────────────────────────────────────────────────────

static Settings    g_settings;
static bool        g_apMode      = false;
static ClaudeData  g_claude;
static CodexData   g_codex;

static uint8_t     g_activeIdx[kChannelCount];   // indices into kChannels[] that are enabled
static int         g_activeCount = 0;
static int         g_activePtr   = 0;     // which active channel is on screen

static uint32_t    g_lastRefresh = 0;     // millis of the last completed fetch job
static uint32_t    g_lastSlide   = 0;
static bool        g_nightFace   = false; // night window + mode clock/dark

// App remote control (design 2026-11-26.5), RAM only — R-DK-4: lost on
// reboot, the saved autoRotate / night settings are never touched.
static Control::Rotation g_rot;           // rotation paused + frozen slide time
static bool        g_screenOff   = false; // backlight off on the app's command

// The app is the computer, the device its screen (design 2026-11-26.6 / .7,
// P-2026-11-26.14), RAM only: the open windows the app sends down, and a
// context menu drawn over the screen. The device never rotates channels.
static Control::Windows g_windows;
static Control::Menu    g_menu;
static Control::PowerState g_power;
// Start's "most frequently used" (P-2026-11-27.25): programs opened last, newest first (RAM).
static int8_t g_recent[XPCore::kRecentN] = {XPCore::PROG_NONE, XPCore::PROG_NONE, XPCore::PROG_NONE};      // the app's power button (R-DK-20)
// The Clock window as the app touched it (P-2026-11-26.22) and the last SNTP sync.
static ClockCore::View  g_clockView;
// Task Manager (P-2026-11-28.28): the app's tab / row, and the samples it draws (once a second, RAM).
static Perf::View       g_taskMgrView;
static DisplayCore::View g_displayView;
static CalcCore::View   g_calcView;
static ExplorerCore::View g_explorerView; // Explorer as the app touched it (P-2026-11-28.32)       // Máy tính bỏ túi as the app sent it (P-2026-11-28.31)   // Display Properties as the app touched it (P-2026-11-28.30)
static Cpl::State       g_cpl;            // Thêm / gỡ, Cài đặt, Vùng, Thẻ agent (P-2026-11-29.34)
// RAM 2026-11-29 (as XP: closing a game / Máy tính bỏ túi loses it): these programs' state lives on the heap only while
// their window is open — get() makes it (value-initialised: a fresh game), loop() lets it go once the window is closed.
template <typename T>
struct OnOpen {
    T* p = nullptr;
    T& get() {
        if (!p) p = new (std::nothrow) T();   // ~50–150 B; a failure here means the heap is gone anyway
        return *p;
    }
    void drop() { delete p; p = nullptr; }
};
static OnOpen<Sol::Game>      g_solBox;     // Xếp bài's game (P-2026-11-29.35, ~90 B)
static OnOpen<FreeCell::Game> g_fcBox;      // FreeCell's game (P-2026-11-29.41, ~150 B with its Hoàn tác)
static OnOpen<CalcCore::State> g_calcBox;   // Máy tính bỏ túi's arithmetic (stage 5, ~80 B)
static OnOpen<Mines::Game>    g_minesBox;   // Dò mìn's game (stage 4, ~44 B)
#define g_sol (g_solBox.get())
#define g_fc (g_fcBox.get())
#define g_calc (g_calcBox.get())
#define g_minesGame (g_minesBox.get())
static NoteCore::View   g_note;           // Ghi chú: the note shown, its scroll, the Mở box
static Perf::History    g_perf;
static uint32_t         g_perfSeq = 0, g_heapTotal = 0, g_idleUs = 0;
// P-2026-11-29.37 (XP-TM-MenuOptions / -MenuView): Thu nhỏ khi dùng (XP's default: on), Tốc độ cập nhật (0 Cao 0.5 s,
// 1 Thường 1 s, 2 Thấp 4 s, 3 Tạm dừng), Làm mới ngay (a sample now). RAM only, as XP's session.
static bool             g_tmMinOnUse = true, g_perfNow = false;
static XPAbout::Info    g_about;          // P-2026-11-29.38: the About box (prog −1 = none), its numbers from opening
static Props::View      g_props{};        // P-2026-11-29.39: what the Thuộc tính window shows
static Help::View       g_help{};         // P-2026-11-29.42: the help page shown, its scroll, its history
static NetStat::View    g_netStat{};      // P-2026-11-29.44: Trạng thái kết nối's tab
static uint32_t         g_wifiSince = 0;  //   millis() the Wi-Fi link came up (0 = not connected)
static RunCore::Box*      g_run = nullptr;      // P-2026-11-29.45: the Run box (on the heap only while it is up)
static SearchCore::State* g_search = nullptr;   //   Kết quả tìm kiếm (on the heap only while its window is open)
static uint32_t           g_caretAt = 0;        //   the caret's next blink (500 ms, XP)
static bool               g_caretOn = true;
// P-2026-11-29.46: Windows Media Player — its state (~750 B) and the last frame (≤ 10 KB) on the heap while open.
static MediaCore::State* g_media = nullptr;
static uint8_t*          g_frame = nullptr;     // the last frame (JPEG) — a cursor repaint decodes it again
static size_t            g_frameLen = 0;
static int8_t            g_videoCount = -1;     // what the app listed last (Tài liệu của tôi's "<N> tệp"), −1 unknown
static uint32_t          g_frameAt = 0;         // the next frame asked then
static uint8_t           g_frameFails = 0;
static bool              g_mediaBar = false;    // full screen: the bar shows (the mouse moved)
static uint32_t          g_mediaBarUntil = 0;
static void mediaOpen();
static bool mediaMenu(uint8_t label);
static bool mediaOnScreen();
static bool mediaFullOnScreen();
static void mediaDo(const MediaCore::Act& a);
static uint8_t          g_tmSpeed = 1;
static volatile uint32_t g_ntpLast = 0;
static bool        g_wantHome    = true;  // boot: the desktop as soon as it can show

// ── Fetch scheduler state ────────────────────────────────────────────────────

enum Job : uint8_t { JOB_CLAUDE, JOB_CODEX, JOB_CODEX_RESETS, JOB_WEATHER, JOB_STATUS_CLAUDE,
                    JOB_STATUS_OPENAI, JOB_COUNT };
static const char* kJobName[JOB_COUNT] = {"claude", "codex", "codex-resets", "weather",
                                          "status-claude", "status-openai"};

static uint32_t g_jobDue[JOB_COUNT];      // millis when due (0 = now)
static uint32_t g_lastJobStart = 0;
static uint32_t g_heapRefusals = 0;       // jobs deferred by the heap gate
static uint32_t g_minMaxBlk    = 0xFFFFFFFF;

// ── Accessors for web.cpp / channels ────────────────────────────────────────

const char* mainActiveChannelName() {
    if (g_activeCount == 0) return "none";
    return kChannels[g_activeIdx[g_activePtr]].name;
}
int  mainEnabledCount()    { return g_activeCount; }
int  mainTotalCount()      { return kChannelCount; }
uint32_t mainLastRefreshMs() { return g_lastRefresh; }
const char* mainEnabledChannelName(int idx) {
    if (idx < 0 || idx >= g_activeCount) return nullptr;
    return kChannels[g_activeIdx[idx]].name;
}
const ClaudeData* mainClaudeData() { return &g_claude; }
const CodexData*  mainCodexData()  { return &g_codex; }
bool     mainNightFace()    { return g_nightFace; }
bool     mainPinApprovals()   { return g_settings.pinApprovals; }
bool     mainAgentNightShow() { return g_settings.agentNightShow; }
uint32_t mainApprovalTtlS()   { return (uint32_t)g_settings.approvalTtlMin * 60UL; }
bool     mainAgentDoneCards() { return g_settings.agentDoneCards; }
bool     mainPaused()       { return g_rot.paused; }
int8_t   mainSelectedIcon() { return g_windows.sel; }
const ClockCore::View& mainClockView() { return g_clockView; }
const Perf::View& mainTaskMgrView() { return g_taskMgrView; }
const DisplayCore::View& mainDisplayView() { return g_displayView; }
const CalcCore::View& mainCalcView() { return g_calcView; }
const ExplorerCore::View& mainExplorerView() { return g_explorerView; }
const Cpl::State& mainCpl() { return g_cpl; }
Sol::Game& mainSol() { return g_sol; }
const NoteCore::View& mainNote() { return g_note; }

// A new Xếp bài deal (the device's RNG).
static void solDeal() { Sol::deal(g_sol, [](int n) { return (int)(RANDOM_REG32 % (uint32_t)n); }); }

// Ghi chú opens on the newest note (none → a blank "Không tên").
static void noteFresh() {
    g_note = NoteCore::View();
    Notes::Info one;
    if (Notes::list(&one, 1)) strncpy(g_note.file, one.name, sizeof(g_note.file) - 1);
}
const Perf::History& mainPerf() { return g_perf; }
uint32_t mainPerfSeq() { return g_perfSeq; }
uint32_t mainHeapTotal() { return g_heapTotal; }
uint32_t mainNtpLast()      { return g_ntpLast; }
const Control::Windows& mainWindows() { return g_windows; }
const Control::Menu&    mainMenu()    { return g_menu; }
bool     mainScreenOn()     { return !g_screenOff; }
// What the Start menu lists (P-2026-11-27.25): installed programs + the 3 opened last.
PointerCore::StartInputs mainStartInputs() {
    PointerCore::StartInputs si;
    si.in = XPCore::installedOf(g_settings.skillsOn.c_str(), g_settings.showAgents);
    for (int i = 0; i < XPCore::kRecentN; i++) si.recent[i] = g_recent[i];
    return si;
}
const int8_t* mainRecent() { return g_recent; }
const char* mainPowerName() { return Control::powerName(g_power.p); }
int mainHot() { return XP::hot(); }
uint32_t mainHeapRefusals() { return g_heapRefusals; }
uint32_t mainMinMaxBlock()  { return g_minMaxBlk; }

// ── Helpers ──────────────────────────────────────────────────────────────────

static ChannelCtx makeCtx() {
    return ChannelCtx { &g_settings, &g_claude, &g_codex, millis() };
}

static bool timeSynced() { return time(nullptr) > 1000000000L; }

static bool nightNow() {
    if (!timeSynced() || g_settings.nightMode == Night::NONE) return false;
    time_t t = time(nullptr);
    struct tm tm; localtime_r(&t, &tm);
    return Night::inWindow(tm.tm_hour * 60 + tm.tm_min,
                           g_settings.nightStartMin, g_settings.nightEndMin);
}

// Idle dim: no agent activity (hook event, pushed card, queue change) for
// kIdleDimMs → the backlight drops to at most kIdleDimPct. A card holding the
// screen (approval, question) always counts as activity. Night rules still
// decide first; this only ever makes the panel dimmer.
static constexpr uint32_t kIdleDimMs  = 15UL * 60UL * 1000UL;
static constexpr uint8_t  kIdleDimPct = 15;

static bool idleNow() {
    if (!g_settings.idleDim || g_apMode) return false;
    if (chAttentionEnabled(makeCtx())) return false;
    return millis() - AttentionQueue::lastActivityMs() >= kIdleDimMs;
}

static void applyBrightness() {
    ChannelCtx ctx = makeCtx();
    bool night = nightNow();
    uint8_t pct = Night::brightness((Night::Mode)g_settings.nightMode, night,
                                    chAttentionEnabled(ctx), g_settings.brightness,
                                    g_settings.nightBright);
    if (idleNow() && pct > kIdleDimPct) pct = kIdleDimPct;
    // Screen off from the app: dark until a card that needs the user holds the screen.
    pct = (uint8_t)Control::brightness(pct, g_screenOff, g_screenOff && chAttentionWakesScreen());
    Display::setBrightness(pct);
}

static void recomputeActive() {
    // Keep showing the same channel across a recompute when it is still enabled.
    const char* cur = g_activeCount ? kChannels[g_activeIdx[g_activePtr]].name : nullptr;
    g_nightFace = nightNow() && g_settings.nightMode >= Night::CLOCK;
    ChannelCtx ctx = makeCtx();
    const char* skillsOn = g_settings.skillsOn.c_str();
    g_activeCount = 0;
    for (int i = 0; i < kChannelCount; i++) {
        // The night face replaces rotation: only it (and an alert card) runs.
        if (g_nightFace && strcmp(kChannels[i].name, "Night") && strcmp(kChannels[i].name, "Attention"))
            continue;
        // Logged off: only the welcome screen (and an alert card).
        if (g_loggedOff && strcmp(kChannels[i].name, "LogOn") && strcmp(kChannels[i].name, "Attention")) continue;
        // The slide show: only it (and an alert card).
        if (g_slideOn && strcmp(kChannels[i].name, "Slideshow") && strcmp(kChannels[i].name, "Attention")) continue;
        // Enabled skills' channels + system ones (R-SK-2).
        if (!Skill::shows(kChannels[i].skill, skillsOn)) continue;
        if (kChannels[i].enabled(ctx)) g_activeIdx[g_activeCount++] = i;
    }
    // Keep the same channel; when it is gone (a card ended, the night is over,
    // a skill turned off) the top window comes back, else the desktop
    // (P-2026-11-26.14: no rotation, the screen shows what the app opened).
    auto find = [](const char* name) {
        for (int i = 0; name && i < g_activeCount; i++)
            if (!strcasecmp(kChannels[g_activeIdx[i]].name, name)) return i;
        return -1;
    };
    int at = find(cur);
    if (at < 0) at = find(XPCore::progName(g_windows.top));
    if (at < 0) at = find("Home");
    g_activePtr = at < 0 ? 0 : at;
}

// A program whose channel is on now (its skill enabled, its show* flag on).
static bool progInstalled(int p) {
    const char* name = XPCore::progName(p);
    for (int i = 0; name && i < g_activeCount; i++)
        if (!strcasecmp(kChannels[g_activeIdx[i]].name, name)) return true;
    return false;
}

// Agents waiting on the user (approval / question) — the badge on the
// taskbar's Claude button.
static int waitingNow() {
    return Attention::countWaiting(AttentionQueue::get(), AttentionQueue::now());
}

// The device never rotates channels (P-2026-11-26.14). A Photo window still
// steps through its photos, like XP's picture viewer slideshow.
static bool photoSlideshow() {
    return !g_nightFace && g_activeCount && g_slideOn && !chPhotoIsPaused()   // P-2026-11-29.36: only the slide show
        && !strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Slideshow");
}

// A new slide starts now (a paused rotation stays paused, at its start).
static void markSlide(uint32_t now) {
    g_lastSlide = now;
    Control::restart(g_rot);
}

static uint32_t slideMs() { return (uint32_t)g_settings.channelSec * 1000UL; }

// What the taskbar shows now (P-2026-11-26.14): one button per open window,
// the top one pressed while it is on screen, the Claude window's button
// orange on a card that needs the user, the waiting badge on it.
static XPCore::BarState barState(uint32_t) {
    XPCore::BarState s;
    s.badge = (int8_t)XPCore::badgeGlyph(waitingNow());
    int8_t open[XPCore::PROG_COUNT];
    int n = 0;
    for (int i = 0; i < g_windows.n; i++)
        if (progInstalled(g_windows.open[i])) open[n++] = g_windows.open[i];
    const char* name = g_activeCount ? kChannels[g_activeIdx[g_activePtr]].name : nullptr;
    s.trayWeather = Skill::inList(g_settings.skillsOn.c_str(), "weather");
    XPCore::fillBar(s, open, n, g_windows.top, XPCore::progOf(name), XPCore::slotsFor(s.trayWeather));
    s.flash = name && !strcmp(name, "Attention") && chAttentionNeedsYou();
    s.startDown = g_menu.kind == XPCore::MENU_START;
    return s;
}

// The channel drawActive() painted last (to see the desktop come up / go away).
static const char* g_drawnName = nullptr;

// Opening a window (P-2026-11-26.16, XP-Open): the empty frame is up and the
// content comes at g_contentAt; a window being restored from / minimized to
// its taskbar button zooms (XP "animate windows").
static bool     g_contentDue = false;
static uint32_t g_contentAt  = 0;
static int8_t   g_restoring  = XPCore::PROG_NONE;   // minimized program coming back up
static int8_t   g_minimizing = XPCore::PROG_NONE;   // program going down to its button

static bool isHome(const char* name) { return name && !strcmp(name, "Home"); }

// What drawActive() painted last (P-2026-11-26.21: no tray balloon any more).
static void noteDrawn(const char* name) { g_drawnName = name; }

// Taskbar slot showing program [p] in [s], -1 = none.
static int slotOf(const XPCore::BarState& s, int p) {
    for (int i = 0; p >= 0 && i < XPCore::kSlots; i++) if (s.prog[i] == p) return i;
    return -1;
}

// P-2026-11-27.24 (XP-Pointer): the Start menu row / sub-menu row / Tắt máy tính button under the
// mouse cursor (the device knows the geometry, pointer_core.h); the app's hover (arrow keys) wins.
static int8_t g_autoHover = -1, g_autoSub = -1, g_autoFItem = -1;
// P-2026-11-29.33: an All Programs folder opens / closes after the pointer rests 400 ms on a row (XP's
// MenuShowDelay); a click opens it at once. -2 = nothing pending.
static int8_t g_folderWant = -2;
static uint32_t g_folderAt = 0;
static bool g_folderKeys = false;   // the keys opened / closed the folder: the pointer's rest leaves it until it moves
static void repaintRect(int x, int y, int w, int h);

static Control::Menu litMenu() {
    Control::Menu m = g_menu;
    if (m.kind == XPCore::MENU_START || m.kind == XPCore::MENU_TURNOFF || m.kind == XPCore::MENU_LOGOFF) {
        if (m.hover < 0) m.hover = g_autoHover;
        if (m.sub < 0) m.sub = g_autoSub;
        if (m.fitem < 0) m.fitem = g_autoFItem;
    }
    return m;
}

// The open menu: the Start menu (P-2026-11-26.20), Tắt máy tính (P-2026-11-27.24) or a context
// menu (P-2026-11-26.14).
static void paintMenu() {
    const Control::Menu m = litMenu();
    if (m.kind == XPCore::MENU_START) XPStart::draw(m, g_settings.skillsOn.c_str());
    else if (m.kind == XPCore::MENU_TURNOFF) XPTurnOff::draw(m.hover);
    else if (m.kind == XPCore::MENU_LOGOFF) XPTurnOff::drawLogOff(m.hover);
    else if (m.kind == XPCore::MENU_ALTTAB) XPAltTab::draw(m);
    else XPMenu::draw(m);
}

// Another row lit on the same menu: only what changed repaints.
static void relightMenu(const Control::Menu& was) {
    const Control::Menu now = litMenu();
    if (now.kind == XPCore::MENU_START) {
        XPStart::relight(was, now, g_settings.skillsOn.c_str());
        // A folder's menu closed / moved: only the box it covered repaints (Start under it).
        if (was.folder >= 0 && was.folder != now.folder) {
            int x, y, w, h;
            XPStart::folderRect(was, g_settings.skillsOn.c_str(), x, y, w, h);
            if (w) repaintRect(x, y, w, h);
        }
    } else if (now.kind == XPCore::MENU_TURNOFF) XPTurnOff::relight(was.hover, now.hover);
    else if (now.kind == XPCore::MENU_LOGOFF) XPTurnOff::relightLogOff(was.hover, now.hover);
    else if (now.kind == XPCore::MENU_ALTTAB) XPAltTab::relight(was, now);
    else if (XPCore::contextMenu(now.kind) && was.folder >= 0 && was.folder != now.folder) {
        int16_t r[4];   // P-2026-11-29.40: the sub-menu went: only its box repaints (the menu drawn with it)
        XPMenu::ctxSubRect(was, r);
        if (r[2]) repaintRect(r[0], r[1], r[2], r[3]);
        XPMenu::relight(was, now);   // L-13: the rows that changed outside it
    } else if (now.kind == XPCore::MENU_DROP && was.folder >= 0 && was.folder != now.folder) {
        int16_t r[3][4];   // P-2026-11-29.37: the sub-menu went: only its box repaints (the menu drawn with it)
        XPMenu::dropRects(was, r);
        repaintRect(r[1][0], r[1][1], r[1][2], r[1][3]);
        XPMenu::relight(was, now);
    } else if (XPCore::contextMenu(now.kind) || now.kind == XPCore::MENU_DROP) {
        XPMenu::relight(was, now);   // L-13: only the rows that changed (the whole menu blinked)
    } else XPMenu::draw(now);
}

// P-2026-11-29.38: the About box is up over the window on screen (it stays with its window; a closed window drops it).
int mainAboutProg() { return g_about.prog; }
const Props::View& mainProps() { return g_props; }
FreeCell::Game& mainFreeCell() { return g_fc; }
Help::View& mainHelp() { return g_help; }
const NetStat::View& mainNetStat() { return g_netStat; }
uint32_t mainWifiSince() { return g_wifiSince; }
static void drawActive();
bool mainShowChannel(const char* name);
static bool onScreenHelp() {   // the Help window is on screen, nothing over it
    return g_activeCount && !strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Help") && g_menu.kind == XPCore::MENU_NONE
        && !g_contentDue;
}
// P-2026-11-29.42: Trợ giúp và hỗ trợ at [page] — a program's Chủ đề trợ giúp (its page, no history), Mục lục from
// Start / Explorer; the window already open turns to it (as XP's Help: one window) and comes up.
static void helpOpen(uint8_t page) {
    const bool open = Control::isOpen(g_windows, XPCore::PROG_HELP);
    if (open) g_help = Help::go(g_help, page);
    else { g_help = Help::View{}; g_help.page = page; g_help.hot = -1; }
    if (!strcmp(mainActiveChannelName(), "Help")) { drawActive(); Cursor::overlay(); }
    else mainShowChannel("Help");
}
static uint8_t helpPageOf(int prog) {
    switch (prog) {   // the program's page (Explorer: Mục lục)
        case XPCore::PROG_CALC: return Help::P_CALC;
        case XPCore::PROG_TASKMGR: return Help::P_TASKMGR;
        case XPCore::PROG_NOTE: return Help::P_NOTE;
        case XPCore::PROG_SOL: return Help::P_SOL;
        case XPCore::PROG_MINES: return Help::P_MINES;
        case XPCore::PROG_FREECELL: return Help::P_FREECELL;
        default: return Help::P_CONTENTS;
    }
}
static void helpChanged(const Help::View& v) {
    g_help = v;
    if (onScreenHelp()) { chHelpPage(); Cursor::overlay(); }
}
// A new FreeCell deal: [number] 1..32000, 0 = a random one (Ván mới).
static void fcDeal(uint16_t number) {
    FreeCell::deal(g_fc, number ? number : (uint16_t)(RANDOM_REG32 % 32000u + 1));
}
bool mainTrayClock() { return g_settings.trayClock; }

static bool aboutShown() {
    if (g_about.prog < 0 || !g_activeCount) return false;
    if (!Control::isOpen(g_windows, g_about.prog)) { g_about.prog = -1; return false; }
    return XPCore::progOf(kChannels[g_activeIdx[g_activePtr]].name) == g_about.prog && !g_contentDue;
}

// P-2026-11-29.45: the Run box is up over the screen (not over a card / the night face / a window still opening).
static bool runShown() {
    if (!g_run || !g_activeCount || g_contentDue || g_power.p != Control::POWER_ON) return false;
    const char* name = kChannels[g_activeIdx[g_activePtr]].name;
    return XPCore::buttonFor(name) != XPCore::BTN_NO_BAR && strcmp(name, "Attention");
}
// The bottom of its list (0 = closed / the error box): the list may reach over the taskbar.
static int runListBottom() {
    if (!runShown() || g_run->err) return 0;
    const int h = RunCore::listH(*g_run);
    return h ? RunCore::kListY + h : 0;
}
SearchCore::State* mainSearch() { return g_search; }
int mainRunState() { return !g_run ? 0 : g_run->err ? 2 : 1; }
bool mainSearchCaret() { return g_caretOn; }
static void caretReset() { g_caretOn = true; g_caretAt = millis() + 500; }

// A context menu stays over the screen it was opened on (not on Night / cards).
static void drawMenuOver(const char* name) {
    if (aboutShown()) XPAbout::draw(g_about);
    if (runShown()) { caretReset(); XPRun::draw(*g_run); }
    if (g_menu.kind == XPCore::MENU_NONE) return;
    if (XPCore::buttonFor(name) == XPCore::BTN_NO_BAR || !strcmp(name, "Attention")) g_menu = Control::Menu();
    else paintMenu();
}

static void drawActive() {
    // P-2026-11-27.24: the power screens (đang tắt máy, boot, welcome) own the panel.
    if (Control::powerScreen(g_power.p)) return;
    g_contentDue = false;
    const bool afterSystem = Display::systemScreenShown();
    if (g_activeCount == 0) {
        noteDrawn(nullptr);
        g_restoring = g_minimizing = XPCore::PROG_NONE;
        XP::drawNoChannels();                               // XP-NoChannels
        Taskbar::draw(barState(millis()), g_settings.clock24h);
        Cursor::screenRepainted();
        return;
    }
    // Re-arm splash/connecting/OTA partial-redraw state in case we re-enter
    // a system screen later (e.g., WiFi reconnect drops to drawConnecting).
    Display::resetSystemScreens();
    ChannelCtx ctx = makeCtx();
    const char* name = kChannels[g_activeIdx[g_activePtr]].name;
    const char* prev = g_drawnName;
    noteDrawn(name);
    XP::setDefaultIcon(XPCore::iconFor(name));   // for the legacy Display::statusBar

    // P-2026-11-26.16 (XP-Open). 1. The window's button presses first: with the
    // taskbar still on screen only the changed buttons repaint.
    const bool hasBar = XPCore::buttonFor(name) != XPCore::BTN_NO_BAR;
    const bool barKept = hasBar && Taskbar::shown() && !afterSystem;
    const XPCore::BarState bar = barState(millis());
    if (barKept) Taskbar::update(bar, g_settings.clock24h);
    // 2. Restoring a minimized window: its title bar zooms up from the button;
    //    minimizing: down to it, then the desktop. Nothing else zooms (XP).
    if (barKept) {
        const int p = XPCore::progOf(name);
        if (isHome(name) && g_minimizing >= 0) {
            const int slot = slotOf(bar, g_minimizing);
            if (slot >= 0) XP::zoom(slot, false);
        } else if (p >= 0 && p == g_restoring) {
            const int slot = slotOf(bar, p);
            if (slot >= 0) XP::zoom(slot, true);
        }
    }
    g_restoring = g_minimizing = XPCore::PROG_NONE;
    // 3. A window that just came up shows its empty frame + the wait cursor for
    //    200 ms; the content comes from loop(). Back from a card / the night
    //    face, or a repaint of the same window: the content at once.
    const bool fresh = !prev || strcmp(prev, name);
    const bool revealed = prev && (!strcmp(prev, "Attention") || !strcmp(prev, "Night"));
    if (fresh && !revealed && XPCore::framesFirst(name)) {
        const XPCore::WinFrame f = XPCore::frameOf(name);
        XP::emptyFrame(f.title, f.icon, f.status);
        g_contentDue = true;
        g_contentAt = millis() + XPCore::kEmptyFrameMs;
    } else {
        kChannels[g_activeIdx[g_activePtr]].draw(ctx);
    }
    // Taskbar (main.cpp owns y 214..239); none on Night.
    if (!hasBar) Taskbar::hide();
    else if (!barKept) Taskbar::draw(bar, g_settings.clock24h);
    if (!g_contentDue) drawMenuOver(name);
    Cursor::screenRepainted();
}

// 4. The content of a window whose empty frame is up (see drawActive).
static void drawDueContent(uint32_t now) {
    if (!g_contentDue || (int32_t)(now - g_contentAt) < 0 || !g_activeCount) return;
    g_contentDue = false;
    ChannelCtx ctx = makeCtx();
    const char* name = kChannels[g_activeIdx[g_activePtr]].name;
    kChannels[g_activeIdx[g_activePtr]].draw(ctx);
    drawMenuOver(name);
    Cursor::overlay();
}

// The screen again, clipped to (x, y, w, h): the mouse cursor left that box
// and the panel can't be read back (cursor.h). The window's tick() runs first
// so the values its draw() seeds are the ones the rest of the screen shows;
// draw() sees Display::repainting() and skips its side effects.
#ifdef GLIMMER_PROF
uint32_t g_prof[12];   // -D GLIMMER_PROF (diagnosis): µs of the last cursor repaint — tick, begin, draw, taskbar, menu, push, fonts, #fonts; 8–11 free for a channel
#define PROF_AT(i) do { const uint32_t t_ = micros(); g_prof[i] = t_ - prof_t; prof_t = t_; } while (0)
#else
#define PROF_AT(i) do {} while (0)
#endif
static void repaintRect(int x, int y, int w, int h) {
    if (g_apMode || !g_activeCount) return;
#ifdef GLIMMER_PROF
    uint32_t prof_t = micros();
    g_prof[6] = g_prof[7] = 0;
#endif
    const Channel& ch = kChannels[g_activeIdx[g_activePtr]];
    if (!g_contentDue && g_menu.kind == XPCore::MENU_NONE && ch.tick && !aboutShown() && !runShown()) ch.tick(makeCtx());
    PROF_AT(0);
    Display::beginRepaint(x, y, w, h);
    PROF_AT(1);
    // L-9: the Start menu covers (0, 0)–(239, 213) — a box inside it needs no window under it.
    const bool underStart = g_menu.kind == XPCore::MENU_START && y + h <= Layout::TASKBAR_Y;
    if (underStart) {
        // nothing: paintMenu() below covers the whole box
    } else if (g_contentDue) {
        const XPCore::WinFrame f = XPCore::frameOf(ch.name);
        XP::emptyFrame(f.title, f.icon, f.status);
    } else {
        ch.draw(makeCtx());
    }
    PROF_AT(2);
    if (y + h > Layout::TASKBAR_Y) Taskbar::repaint();
    PROF_AT(3);
    if (!underStart && aboutShown()) XPAbout::draw(g_about);
    if (!underStart && runShown()) XPRun::draw(*g_run);   // P-2026-11-29.45 (its list may reach over the taskbar)
    if (g_menu.kind != XPCore::MENU_NONE) paintMenu();
    PROF_AT(4);
    Display::endRepaint();
    PROF_AT(5);
}

// Where the mouse cursor may show: a desktop / window / card on a lit screen.
static bool cursorAllowed() {
    return !g_apMode && g_activeCount && g_power.p == Control::POWER_ON && !g_nightFace && !g_screenOff
        && !Display::systemScreenShown()
        && !(g_slideOn && !g_slideBar)   // the slide show hides the pointer while it rests (XP)
        && strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Night");
}

// /api/channel {"name":"Home","zoom":"min"} — the app's _ button: the window on
// screen goes down to its taskbar button (zooms), unlike close / Show desktop.
void mainNoteMinimize() {
    if (!g_activeCount) return;
    const int p = XPCore::progOf(kChannels[g_activeIdx[g_activePtr]].name);
    if (p >= 0) g_minimizing = (int8_t)p;
}

// Recompute, and repaint only when what should be on screen changed.
static void refreshScreen(bool force) {
    const char* before = g_activeCount ? kChannels[g_activeIdx[g_activePtr]].name : nullptr;
    int countBefore = g_activeCount;
    recomputeActive();
    const char* after = g_activeCount ? kChannels[g_activeIdx[g_activePtr]].name : nullptr;
    if (force || before != after || countBefore != g_activeCount) {
        drawActive();
        markSlide(millis());
    }
}

// Manual switching (web /api/channel, MCP): closes a context menu; a
// program comes to the top of the open windows (the app sends the full list
// right after; this covers a channel opened without the app).
bool mainShowChannel(const char* name) {
    recomputeActive();
    for (int i = 0; i < g_activeCount; i++) {
        if (!strcasecmp(kChannels[g_activeIdx[i]].name, name)) {
            if (strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Clock") && !strcasecmp(name, "Clock"))
                g_clockView = ClockCore::View();      // the Clock window opens on today, as XP
            if (strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Display") && !strcasecmp(name, "Display"))
                g_displayView = DisplayCore::View();  // Display Properties opens on the saved values, as XP
            // P-2026-11-29.35: a program not running starts fresh (XP) — a new deal, the newest note.
            if (!strcasecmp(name, "Sol") && !Control::isOpen(g_windows, XPCore::PROG_SOL)) solDeal();
            if (!strcasecmp(name, "FreeCell") && !Control::isOpen(g_windows, XPCore::PROG_FREECELL)
                && (!g_fc.number || g_fc.box == FreeCell::BOX_WIN)) fcDeal(0);   // P-.41: a new deal unless one runs
            if (!strcasecmp(name, "Note") && !Control::isOpen(g_windows, XPCore::PROG_NOTE)) noteFresh();
            if (!strcasecmp(name, "NetStatus") && !Control::isOpen(g_windows, XPCore::PROG_NETSTAT))
                g_netStat = NetStat::View{NetStat::TAB_GENERAL, -1};   // P-2026-11-29.44: on Chung, as XP
            if (!strcasecmp(name, "Media") && !Control::isOpen(g_windows, XPCore::PROG_MEDIA)) mediaOpen();   // P-.46
            if (!strcasecmp(name, "Search") && !Control::isOpen(g_windows, XPCore::PROG_SEARCH)) {
                // P-2026-11-29.45: a new Search window starts empty (as XP), its state on the heap while it is open.
                if (!g_search) g_search = new (std::nothrow) SearchCore::State;
                if (g_search) SearchCore::reset(*g_search);
                caretReset();
            }
            if (strcasecmp(kChannels[g_activeIdx[g_activePtr]].name, name)) {   // P-2026-11-29.34: fresh, as XP
                if (!strcasecmp(name, "AddRemove")) g_cpl.ar = Cpl::AddRemove();
                if (!strcasecmp(name, "Control")) g_cpl.ctl = -1;
                if (!strcasecmp(name, "Region")) g_cpl.rg = Cpl::Region();
                if (!strcasecmp(name, "AgentCards")) g_cpl.cd = Cpl::Cards();
            }
            g_activePtr = i;
            g_menu = Control::Menu();
            g_wantHome = false;
            const int p = XPCore::progOf(kChannels[g_activeIdx[i]].name);
            // A minimized window coming back up zooms from its button (XP).
            if (p >= 0 && (g_windows.minMask >> p & 1)) g_restoring = (int8_t)p;
            Control::adopt(g_windows, p);
            XPCore::noteRecent(g_recent, p);
            drawActive();
            markSlide(millis());
            return true;
        }
    }
    return false;
}

void mainNextChannel() {
    recomputeActive();
    if (g_activeCount == 0) return;
    g_activePtr = (g_activePtr + 1) % g_activeCount;
    drawActive();
    markSlide(millis());
}

// The channel before the current one (app d-pad, swipe right).
void mainPrevChannel() {
    recomputeActive();
    if (g_activeCount == 0) return;
    g_activePtr = Control::prevIndex(g_activePtr, g_activeCount);
    drawActive();
    markSlide(millis());
}

// Temporary rotation pause (R-DK-4): no auto-advance, the taskbar's slide
// progress stops where it is; manual next / prev / show still work and keep
// it paused; agent cards still interrupt.
void mainSetPaused(bool paused) {
    uint32_t now = millis();
    if (paused) Control::pause(g_rot, now, g_lastSlide, slideMs());
    else        g_lastSlide = Control::resume(g_rot, now, g_lastSlide);
}

// Backlight off / on now, whatever the night window says (RAM only).
void mainSetScreenOn(bool on) {
    g_screenOff = !on;
    // Tắt máy tính › Chờ (P-2026-11-27.24): the box goes with the screen.
    if (!on && g_menu.kind == XPCore::MENU_TURNOFF) {
        g_menu = Control::Menu();
        drawActive();
        if (Taskbar::shown()) Taskbar::draw(barState(millis()), g_settings.clock24h);   // L-11: the shade off it
    }
    applyBrightness();
}

// The app's power button (R-DK-20). Off: the screen stays as it is while
// shutting down (XP's "shutting down" screen waits for the panel design),
// then goes dark. On: the boot screen, then the desktop with no window open.
// The boot screen (power booting: on, or a restart's second half).
static void showBoot() {
    g_screenOff = false;
    g_menu = Control::Menu();
    XP::setHot(PointerCore::kHotNone);
    Taskbar::hide();
    Display::resetSystemScreens();
    Display::drawSplash("");
    applyBrightness();
}

// XP's "đang tắt máy..." (P-2026-11-27.24, XP-ShutDown) for 1.5 s.
static void showShutDown() {
    g_menu = Control::Menu();
    XP::setHot(PointerCore::kHotNone);
    Taskbar::hide();
    Display::resetSystemScreens();
    Display::drawShutDown();
    applyBrightness();
}

static void powerChanged() {
    if (g_power.p == Control::POWER_BOOTING) showBoot();
    else if (g_power.p == Control::POWER_SHUTTING) showShutDown();
}

void mainSetPower(bool on) {
    if (Control::requestPower(g_power, on, millis())) powerChanged();
}

// Tắt máy tính › Khởi động lại: shut down, then boot again.
void mainRestart() {
    if (Control::requestRestart(g_power, millis())) powerChanged();
}

// Shutting down → off (or booting), booting → welcome 1 s → the desktop (every loop pass).
static void powerTick(uint32_t now) {
    if (g_power.p == Control::POWER_BOOTING) Display::splashStep((now - g_power.since) / 200);
    if (!Control::advancePower(g_power, now)) return;
    if (g_power.p == Control::POWER_BOOTING) {        // a restart: off the shutdown screen, boot
        showBoot();
        return;
    }
    if (g_power.p == Control::POWER_WELCOME) {        // as XP: boot → Welcome → desktop
        Display::resetSystemScreens();
        Display::drawConnecting("", 0);
        return;
    }
    if (g_power.p == Control::POWER_OFF) {
        g_screenOff = true;
        g_windows = Control::Windows();
        g_menu = Control::Menu();
        applyBrightness();
    } else {                                   // on: a fresh start, like opening the app (R-DK-7)
        g_windows = Control::Windows();
        Display::resetSystemScreens();
        if (!mainShowChannel("Home")) drawActive();
        applyBrightness();
    }
}

// The device does not rotate (P-2026-11-26.14): no slide to report.
void mainSlideTiming(uint32_t& totalMs, uint32_t& leftMs) { totalMs = leftMs = 0; }

// The app's open windows (POST /api/windows). The selected desktop icon
// changing on the desktop repaints it; the taskbar catches up by itself.
void mainSetWindows(const Control::Windows& w) {
    const bool selChanged = w.sel != g_windows.sel;
    // The list may come before the /api/channel that shows its top window.
    if (w.top >= 0 && (g_windows.minMask >> w.top & 1) && !(w.minMask >> w.top & 1)) g_restoring = w.top;
    g_windows = w;
    Control::zFromOpen(g_windows);
    if (selChanged && g_activeCount && !strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Home")) drawActive();
}

// A context menu (POST /api/menu): drawn over the screen; closing it repaints
// what was under it (the channel's draw()). Not over Night / cards / setup.
bool mainSetMenu(const Control::Menu& m) {
    if (g_apMode || !g_activeCount) return false;
    const char* name = kChannels[g_activeIdx[g_activePtr]].name;
    if (m.kind != XPCore::MENU_NONE
        && (XPCore::buttonFor(name) == XPCore::BTN_NO_BAR || !strcmp(name, "Attention"))
        && !(m.kind == XPCore::MENU_TURNOFF && name && !strcmp(name, "LogOn"))) return false;   // the welcome's Tắt
    // Alt+Tab with no window open: XP shows no box (P-2026-11-28.29).
    if (m.kind == XPCore::MENU_ALTTAB && !g_windows.n) return false;
    const bool wasOpen = g_menu.kind != XPCore::MENU_NONE;
    const bool unshade = XPCore::shadesTaskbar(g_menu.kind) && !XPCore::shadesTaskbar(m.kind);   // L-11
    const bool startToStart = wasOpen && g_menu.kind == XPCore::MENU_START && m.kind == XPCore::MENU_START;
    const bool hoverOnly = wasOpen && Control::sameMenu(g_menu, m);
    const Control::Menu was = litMenu();
    if (!hoverOnly) { g_autoHover = g_autoSub = g_autoFItem = -1; g_folderWant = -2; }   // a new menu: the cursor's next pass
    if (m.kind != XPCore::MENU_NONE && XP::hot() != PointerCore::kHotNone) {
        const PointerCore::Rect r = PointerCore::hotRect(XP::hot());
        XP::setHot(PointerCore::kHotNone);              // a menu over the screen: nothing hot under it
        if (!wasOpen) repaintRect(r.x, r.y, r.w, r.h);
    }
    if (wasOpen && g_menu.kind == XPCore::MENU_DROP && !hoverOnly) {
        // P-2026-11-29.37: a drop-down goes (closed / another one): only the boxes it covered and the bar repaint.
        int16_t r[3][4];
        XPMenu::dropRects(g_menu, r);
        g_menu = m;
        for (int i = 0; i < 3; i++) if (r[i][2]) repaintRect(r[i][0], r[i][1], r[i][2], r[i][3]);
        if (m.kind != XPCore::MENU_NONE) paintMenu();
        if (Taskbar::shown()) Taskbar::update(barState(millis()), g_settings.clock24h);
        Cursor::overlay();
        return true;
    }
    g_menu = m;
    if (hoverOnly) {
        if (m.kind != XPCore::MENU_NONE) relightMenu(was);   // another item lit (cursor / arrow keys)
    } else if (m.kind != XPCore::MENU_NONE) {
        // Start → Start (All Programs opened / closed): the menu covers its own area.
        if (wasOpen && !startToStart) drawActive();   // moved: repaint under the old one first
        else paintMenu();
    } else if (wasOpen) {
        drawActive();
    }
    // The start button (not under Tắt máy tính's shade: drawActive() already released it). L-11: the shade gone →
    // the whole taskbar again.
    if (unshade && Taskbar::shown()) Taskbar::draw(barState(millis()), g_settings.clock24h);
    else if (Taskbar::shown() && g_menu.kind != XPCore::MENU_TURNOFF) Taskbar::update(barState(millis()), g_settings.clock24h);
    Cursor::overlay();
    return true;
}

// ── The device is the computer (plan app/docs/tasks/2026-11-28-thiet-bi-la-may-tinh.md, stage 1) ──
// Mouse v2: the app sends the buttons; what a click hits and does is worked out here (input_core.h).

Drop::Ctx mainDropCtx();

// What is on screen now, for input_core.
static InputCore::Scene inputScene() {
    InputCore::Scene s;
    const char* name = g_activeCount ? kChannels[g_activeIdx[g_activePtr]].name : nullptr;
    s.desktop = isHome(name);
    s.shown = (int8_t)XPCore::progOf(name);
    s.caption = name && Taskbar::shown() && s.shown >= 0 && (g_contentDue || XPCore::framesFirst(name));
    s.menu = g_menu.kind;
    s.all = g_menu.all;
    s.folder = g_menu.folder;
    s.trashEmpty = Trash::count() == 0;
    s.logon = name && !strcmp(name, "LogOn");
    s.slideshow = name && !strcmp(name, "Slideshow");
    s.mediaFull = name && !strcmp(name, "MediaFull");   // P-2026-11-29.46
    s.about = aboutShown();
    s.run = runShown();                               // P-2026-11-29.45
    s.runErr = s.run && g_run->err;
    s.runListB = (int16_t)runListBottom();
    if (XPCore::contextMenu(s.menu) && g_menu.folder >= 0) {   // P-2026-11-29.40: its sub-menu
        s.dropCtx = mainDropCtx();
        s.dropSub = g_menu.folder;
    }
    s.modal = s.about || (s.shown == XPCore::PROG_SOL && g_sol.box) || (s.shown == XPCore::PROG_NOTE && g_note.open)
           || (s.shown == XPCore::PROG_FREECELL && g_fc.box)
           || (s.shown == XPCore::PROG_EXPLORER && g_explorerView.confirm != ExplorerCore::CONFIRM_NONE);
    if (s.menu == XPCore::MENU_DROP) {   // P-2026-11-29.37
        s.dropCtx = mainDropCtx();
        s.drop = g_menu.drop;
        s.dropSub = g_menu.folder;
    }
    s.bar = Taskbar::state();
    s.nIcons = s.desktop ? XPCore::deskIcons(g_settings.skillsOn.c_str(), s.icons) : 0;
    if (s.menu == XPCore::MENU_START) PointerCore::startLayout(mainStartInputs(), s.start);
    if (XPCore::contextMenu(s.menu)) {
        int mx = g_menu.x, my = g_menu.y;
        XPCore::menuClamp(s.menu, mx, my);
        s.menuX = (int16_t)mx;
        s.menuY = (int16_t)my;
    }
    s.menuMin = g_menu.minimized;
    s.menuProg = g_menu.prog >= 0 ? g_menu.prog : s.shown;
    s.hover = g_menu.hover >= 0 ? g_menu.hover : g_autoHover;
    s.sub = g_menu.sub >= 0 ? g_menu.sub : g_autoSub;
    s.fitem = g_menu.fitem >= 0 ? g_menu.fitem : g_autoFItem;
    s.sel = g_windows.sel;
    return s;
}

void mainSetMines(const Mines::View& v);
void mainSetClock(const ClockCore::View& v, bool sync);
void mainSettingsChanged();
void mainSetTaskMgr(const Perf::View& v);
void mainSetDisplay(const DisplayCore::View& v);
void mainSetCalc(const CalcCore::View& v);
bool mainSetExplorer(const ExplorerCore::View& v, const char* what);
static void applyClick(const InputCore::Action& a);
static void insideKey(const InputCore::Action& a);

static uint32_t g_calcUpAt = 0;       // the key drawn pressed lets go then (0 = none)

static void calcPress(int k) {
    CalcCore::press(g_calc, k);
    mainSetCalc(CalcCore::viewOf(g_calc, (int8_t)k));
    g_calcUpAt = millis() + 150;
}

// Rows of Trình quản lý tác vụ › Ứng dụng: the open windows but itself, opening order (as ch_taskmgr.cpp).
static int taskRows(int8_t* out) {
    int n = 0;
    for (int i = 0; i < g_windows.n && n < 5; i++)
        if (g_windows.open[i] != XPCore::PROG_TASKMGR) out[n++] = g_windows.open[i];
    return n;
}

static DisplayCore::Saved displaySaved() {
    DisplayCore::Saved s;
    s.wall = g_settings.wallpaperMode; s.saver = g_settings.nightMode; s.bright = g_settings.brightness;
    s.invert = g_settings.invertDisplay; s.idle = g_settings.idleDim;
    return s;
}

// Thuộc tính màn hình › OK / Áp dụng: the values shown become the device's settings (saved).
static void displaySave() {
    const DisplayCore::Shown o = DisplayCore::shown(g_displayView, displaySaved());
    g_settings.wallpaperMode = o.wall; g_settings.nightMode = o.saver; g_settings.brightness = o.bright;
    g_settings.invertDisplay = o.invert; g_settings.idleDim = o.idle;
    Storage::save(g_settings);
    mainSettingsChanged();
    mainSetDisplay(g_displayView);
}

static void closeShown(int p) { InputCore::Action c; c.kind = InputCore::ACT_CLOSE; c.prog = (int8_t)p; applyClick(c); }

// ── P-2026-11-29.34: Thêm / gỡ chương trình, Cài đặt, Vùng, Thẻ agent ──

// Window [p]'s state changed: on screen only what changed repaints.
static void cplChanged(int p) {
    if (!g_activeCount || XPCore::progOf(kChannels[g_activeIdx[g_activePtr]].name) != p
        || g_menu.kind != XPCore::MENU_NONE || g_contentDue) return;
    if (!chCplSet(p, &g_settings)) drawActive();
    Cursor::overlay();
}

static Cpl::Saved cplSaved() {
    Cpl::Saved s;
    s.h24 = g_settings.clock24h; s.pin = g_settings.pinApprovals;
    s.list = g_settings.showAgents; s.night = g_settings.agentNightShow;
    return s;
}

// Thêm / gỡ: pack [skill] on / off on the device (R-SK-1: never the last one) — saved; the windows of the
// programs it took away close; the desktop icons, Start and the tray follow (the app reads skills_on back).
static void cplSetPack(int skill, bool on) {
    char csv[48];
    Cpl::toggled(g_settings.skillsOn.c_str(), skill, on, csv, sizeof(csv));
    if (!*csv) return;
    g_settings.skillsOn = csv;
    g_cpl.ar.sel = -1;
    g_cpl.ar.confirm = false;
    recomputeActive();
    Control::prune(g_windows, [](int p) { return progInstalled(p); });   // its windows close
    Storage::save(g_settings);
    mainSettingsChanged();
}

// Vùng / Thẻ agent › OK / Áp dụng: the values shown become the device's settings (saved).
static void cplSave(int p) {
    const Cpl::Saved s = cplSaved();
    if (p == XPCore::PROG_REGION) {
        g_settings.clock24h = Cpl::shownH24(g_cpl.rg, s);
        g_cpl.rg = Cpl::Region();
    } else {
        g_settings.pinApprovals = Cpl::shownPin(g_cpl.cd, s);
        g_settings.showAgents = Cpl::shownList(g_cpl.cd, s);
        g_settings.agentNightShow = Cpl::shownNight(g_cpl.cd, s);
        g_cpl.cd = Cpl::Cards();
    }
    Storage::save(g_settings);
    mainSettingsChanged();
}

static void cplOpenItem(int i) {
    const int p = i == Cpl::IT_DISPLAY ? XPCore::PROG_DISPLAY : i == Cpl::IT_CLOCK ? XPCore::PROG_CLOCK
                : i == Cpl::IT_ADDREMOVE ? XPCore::PROG_ADDREMOVE : i == Cpl::IT_REGION ? XPCore::PROG_REGION
                : i == Cpl::IT_CARDS ? XPCore::PROG_AGENTCARDS : XPCore::PROG_NONE;
    if (p >= 0) mainShowChannel(XPCore::progName(p));
}

// The row's Gỡ (→ the confirm box) / Thêm (→ on now).
static void cplRowButton() {
    int8_t r[Skill::kCount];
    const int n = Cpl::rows(g_settings.skillsOn.c_str(), g_cpl.ar.tab, r);
    if (g_cpl.ar.sel < 0 || g_cpl.ar.sel >= n) return;
    if (g_cpl.ar.tab == Cpl::TAB_ADD) { cplSetPack(r[g_cpl.ar.sel], true); return; }
    if (Cpl::lastOne(g_settings.skillsOn.c_str(), g_cpl.ar.tab)) return;
    g_cpl.ar.confirm = true;
    cplChanged(XPCore::PROG_ADDREMOVE);
}

static void cplRemoveConfirmed() {
    int8_t r[Skill::kCount];
    const int n = Cpl::rows(g_settings.skillsOn.c_str(), Cpl::TAB_INSTALLED, r);
    const int sel = g_cpl.ar.sel;
    g_cpl.ar.confirm = false;
    if (sel >= 0 && sel < n) cplSetPack(r[sel], false);
    else cplChanged(XPCore::PROG_ADDREMOVE);
}

// ── P-2026-11-29.35: Xếp bài, Ghi chú ──

static bool onScreen(int p) {
    return g_activeCount && XPCore::progOf(kChannels[g_activeIdx[g_activePtr]].name) == p
        && g_menu.kind == XPCore::MENU_NONE && !g_contentDue;
}
static void solChanged() {
    if (!onScreen(XPCore::PROG_SOL)) return;
    if (!chSolSet()) drawActive();
    Cursor::overlay();
}
// P-2026-11-29.41: FreeCell changed — on screen only what changed repaints (a box: the window).
static void fcChanged() {
    if (!onScreen(XPCore::PROG_FREECELL)) return;
    if (!chFreeCellSet()) drawActive();
    Cursor::overlay();
}
// The box's buttons (58, 140) / (126, 140): Cả dãy / Một lá, or Có / Không.
static void fcAnswer(bool first) {
    using namespace FreeCell;
    if (g_fc.box == BOX_EMPTY_COL) answerEmpty(g_fc, first);
    else if (g_fc.box == BOX_WIN) { if (first) fcDeal(0); else g_fc.box = BOX_NONE; }
    else if (g_fc.box == BOX_LOST) {
        if (first) fcDeal(g_fc.number);   // XP: Có = the same deal again
        else { g_fc.box = BOX_NONE; g_fc.stuckSeen = true; }
    }
    drawActive();
    Cursor::overlay();
}

static void noteChanged() {
    if (!onScreen(XPCore::PROG_NOTE)) return;
    chNoteSet();
    Cursor::overlay();
}
static int noteTotal() {
    return g_note.file[0] ? Notes::lines(g_note.file, 0, 0, nullptr, nullptr) : 0;
}
// The Mở box: the note [sel] opens (top of it).
static void noteOpenSel() {
    Notes::Info all[Notes::kMaxFiles];
    const int n = Notes::list(all, Notes::kMaxFiles);
    g_note.open = false;
    if (g_note.sel >= 0 && g_note.sel < n) {
        strncpy(g_note.file, all[g_note.sel].name, sizeof(g_note.file) - 1);
        g_note.file[sizeof(g_note.file) - 1] = 0;
        g_note.top = 0;
    }
    drawActive();   // the title changes
    Cursor::overlay();
}

// ── P-2026-11-29.36: the Picture Viewer ──
static void slideStart() {
    g_slideOn = true;
    g_slideBar = false;
    chSlideBar(false);
    chPhotoPaused(false);
    refreshScreen(true);
    markSlide(millis());
}
static void slideEnd() {
    g_slideOn = false;
    g_slideBar = false;
    chSlideBar(false);
    mainShowChannel("Photo");
    Cursor::overlay();
}
static void photoGone(const char* f);   // P-2026-11-29.39
// The photo on screen to Thùng rác (XP: Delete → Xác nhận xoá tệp → Có).
static void photoDelete() {
    char nm[16];
    Photos::name(Photos::current(), nm, sizeof(nm));
    chPhotoConfirm(false);
    const bool gone = *nm && Trash::moveIn(nm);
    if (gone) photoGone(nm);
    if (gone && Photos::current() < 0 && Photos::total()) Photos::setCurrent(0);
    drawActive();
    Cursor::overlay();
}
static bool photoClick(const InputCore::Action& a) {
    if (a.prog != XPCore::PROG_PHOTO) return false;
    if (chPhotoConfirming()) {
        if (a.x >= 58 && a.x < 114 && a.y >= 134 && a.y < 155) photoDelete();
        else if ((a.x >= 126 && a.x < 182 && a.y >= 134 && a.y < 155) || (a.x >= 204 && a.x < 218 && a.y >= 63 && a.y < 77)) {
            chPhotoConfirm(false); drawActive(); Cursor::overlay();
        }
        return true;
    }
    switch (PhotoView::viewerButton(a.x, a.y)) {
        case PhotoView::B_PREV: chPhotoStep(-1); drawActive(); Cursor::overlay(); break;
        case PhotoView::B_NEXT: chPhotoStep(1); drawActive(); Cursor::overlay(); break;
        case PhotoView::B_SHOW: slideStart(); break;
        case PhotoView::B_DEL:
            if (!chPhotoRemote() && Photos::current() >= 0) { chPhotoConfirm(true); drawActive(); Cursor::overlay(); }
            break;
        default: break;
    }
    return true;
}
static bool photoKey(const InputCore::Action& a) {
    using namespace InputCore;
    if (a.prog != XPCore::PROG_PHOTO) return false;
    const int k = a.arg;
    if (chPhotoConfirming()) {
        if (k == KEY_ENTER) photoDelete();
        else if (k == KEY_ESC) { chPhotoConfirm(false); drawActive(); Cursor::overlay(); }
        return true;
    }
    if (k == KEY_LEFT || k == KEY_UP) { chPhotoStep(-1); drawActive(); Cursor::overlay(); }
    else if (k == KEY_RIGHT || k == KEY_DOWN) { chPhotoStep(1); drawActive(); Cursor::overlay(); }
    else if (k == KEY_DELETE && !chPhotoRemote() && Photos::current() >= 0) { chPhotoConfirm(true); drawActive(); Cursor::overlay(); }
    return true;
}

static bool solNoteClick(const InputCore::Action& a) {
    if (a.prog == XPCore::PROG_FREECELL) {   // P-2026-11-29.41
        if (a.arg == 1) return true;
        if (g_fc.box) {
            if (a.y >= 140 && a.y < 161 && a.x >= 58 && a.x < 114) fcAnswer(true);
            else if (a.y >= 140 && a.y < 161 && a.x >= 126 && a.x < 182) fcAnswer(false);
            return true;
        }
        if (FreeCell::click(g_fc, a.x, a.y, a.dbl) != FreeCell::R_NONE) fcChanged();
        return true;
    }
    if (a.prog == XPCore::PROG_SOL) {
        if (g_sol.box) {
            if (a.x >= 58 && a.x < 114 && a.y >= 140 && a.y < 161) { solDeal(); drawActive(); Cursor::overlay(); }
            else if (a.x >= 126 && a.x < 182 && a.y >= 140 && a.y < 161) { Sol::boxNo(g_sol); solChanged(); }
            return true;
        }
        if (Sol::click(g_sol, a.x, a.y, a.dbl)) solChanged();
        return true;
    }
    if (a.prog != XPCore::PROG_NOTE) return false;
    if (g_note.open) {
        const int row = NoteCore::listRowAt(a.x, a.y);
        if (row >= 0) {
            Notes::Info all[Notes::kMaxFiles];
            const int n = Notes::list(all, Notes::kMaxFiles);
            const int i = NoteCore::listTop(g_note.sel, n) + row;
            if (i < n) {
                g_note.sel = (int8_t)i;
                if (a.dbl) { noteOpenSel(); return true; }
                noteChanged();
            }
        } else if (NoteCore::inOpenBtn(a.x, a.y)) {
            noteOpenSel();
        } else if (NoteCore::inCancelBtn(a.x, a.y) || (a.x >= 210 && a.x < 224 && a.y >= 47 && a.y < 61)) {
            g_note.open = false;
            drawActive();
            Cursor::overlay();
        }
        return true;
    }
    if (g_note.file[0]) {
        const int top = NoteCore::scrollClick(a.x, a.y, g_note.top, noteTotal());
        if (top != g_note.top) { g_note.top = (int16_t)top; noteChanged(); }
    }
    return true;
}

static bool solNoteKey(const InputCore::Action& a) {
    using namespace InputCore;
    const int k = a.arg;
    if (a.prog == XPCore::PROG_FREECELL) {   // P-2026-11-29.41: the box Enter / Esc; Esc lets the card go
        if (g_fc.box) { if (k == KEY_ENTER) fcAnswer(true); else if (k == KEY_ESC) fcAnswer(false); }
        else if (k == KEY_ESC && g_fc.sel >= 0) { g_fc.sel = -1; fcChanged(); }
        return true;
    }
    if (a.prog == XPCore::PROG_SOL) {
        if (g_sol.box) {
            if (k == KEY_ENTER) { solDeal(); drawActive(); Cursor::overlay(); }
            else if (k == KEY_ESC) { Sol::boxNo(g_sol); solChanged(); }
        } else if (k == KEY_ESC && g_sol.selPile >= 0) {
            Sol::unselect(g_sol);
            solChanged();
        }
        return true;
    }
    if (a.prog != XPCore::PROG_NOTE) return false;
    if (g_note.open) {
        Notes::Info all[Notes::kMaxFiles];
        const int n = Notes::list(all, Notes::kMaxFiles);
        if (k == KEY_DOWN && g_note.sel + 1 < n) { g_note.sel++; noteChanged(); }
        else if (k == KEY_UP && g_note.sel > 0) { g_note.sel--; noteChanged(); }
        else if (k == KEY_ENTER) noteOpenSel();
        else if (k == KEY_ESC) { g_note.open = false; drawActive(); Cursor::overlay(); }
        return true;
    }
    if ((k == KEY_DOWN || k == KEY_UP) && g_note.file[0]) {
        const int top = NoteCore::clampTop(g_note.top + (k == KEY_DOWN ? 1 : -1), noteTotal());
        if (top != g_note.top) { g_note.top = (int16_t)top; noteChanged(); }
    }
    return true;
}

static bool cplClick(const InputCore::Action& a) {
    using namespace Cpl;
    const char* on = g_settings.skillsOn.c_str();
    switch (a.prog) {
        case XPCore::PROG_ADDREMOVE: {
            const Hit h = hitAddRemove(on, g_cpl.ar, a.x, a.y);
            switch (h.kind) {
                case HIT_TAB:
                    if (g_cpl.ar.tab != h.value) { g_cpl.ar.tab = (uint8_t)h.value; g_cpl.ar.sel = -1; }
                    break;
                case HIT_ROW: g_cpl.ar.sel = h.value; break;
                case HIT_BUTTON: cplRowButton(); return true;
                case HIT_YES: cplRemoveConfirmed(); return true;
                case HIT_NO: g_cpl.ar.confirm = false; break;
                default: return true;
            }
            cplChanged(a.prog);
            return true;
        }
        case XPCore::PROG_CONTROL: {
            const Hit h = hitControl(a.x, a.y);
            if (h.kind != HIT_ITEM) return true;
            if (a.dbl && h.value >= 0) { cplOpenItem(h.value); return true; }
            g_cpl.ctl = h.value;
            cplChanged(a.prog);
            return true;
        }
        case XPCore::PROG_REGION:
        case XPCore::PROG_AGENTCARDS: {
            const bool region = a.prog == XPCore::PROG_REGION;
            const Hit h = region ? hitRegion(g_cpl.rg, cplSaved(), a.x, a.y) : hitCards(g_cpl.cd, cplSaved(), a.x, a.y);
            switch (h.kind) {
                case HIT_RADIO: g_cpl.rg.h24 = h.value; cplChanged(a.prog); break;
                case HIT_CHECK: g_cpl.cd = toggleCard(g_cpl.cd, cplSaved(), h.value); cplChanged(a.prog); break;
                case HIT_OK: cplSave(a.prog); closeShown(a.prog); break;
                case HIT_CANCEL: closeShown(a.prog); break;
                case HIT_APPLY: cplSave(a.prog); break;
                default: break;
            }
            return true;
        }
        default:
            return false;
    }
}

static bool cplKey(const InputCore::Action& a) {
    using namespace InputCore;
    const int k = a.arg;
    switch (a.prog) {
        case XPCore::PROG_ADDREMOVE: {
            if (g_cpl.ar.confirm) {
                if (k == KEY_ENTER) cplRemoveConfirmed();
                else if (k == KEY_ESC) { g_cpl.ar.confirm = false; cplChanged(a.prog); }
                return true;
            }
            int8_t r[Skill::kCount];
            const int n = Cpl::rows(g_settings.skillsOn.c_str(), g_cpl.ar.tab, r);
            if ((k == KEY_DOWN || k == KEY_UP) && n > 0) {
                const int s = g_cpl.ar.sel;
                g_cpl.ar.sel = (int8_t)(k == KEY_DOWN ? (s < 0 ? 0 : (s + 1 < n ? s + 1 : s)) : (s <= 0 ? 0 : s - 1));
                cplChanged(a.prog);
            } else if (k == KEY_ENTER || (k == KEY_DELETE && g_cpl.ar.tab == Cpl::TAB_INSTALLED)) {
                cplRowButton();
            }
            return true;
        }
        case XPCore::PROG_CONTROL: {
            const int dx = k == KEY_LEFT ? -1 : k == KEY_RIGHT ? 1 : 0, dy = k == KEY_UP ? -1 : k == KEY_DOWN ? 1 : 0;
            if (dx || dy) { g_cpl.ctl = Cpl::moveControl(g_cpl.ctl, dx, dy); cplChanged(a.prog); }
            else if (k == KEY_ENTER) cplOpenItem(g_cpl.ctl);
            return true;
        }
        case XPCore::PROG_REGION:
        case XPCore::PROG_AGENTCARDS:
            if (k == KEY_ESC) closeShown(a.prog);
            else if (k == KEY_ENTER) { cplSave(a.prog); closeShown(a.prog); }
            return true;
        default:
            return false;
    }
}

static void explorerOpenPhoto(ExplorerCore::View v);

// P-2026-11-29.37: what the window tells its drop-downs (dim / ✓ / • / ▾ Quay lại's places).
Drop::Ctx mainDropCtx() {
    Drop::Ctx c{};
    const ExplorerCore::View& v = g_explorerView;
    c.exPlace = v.place;
    c.exSel = v.sel >= 0 && (v.place == ExplorerCore::PLACE_PHOTOS || v.place == ExplorerCore::PLACE_TRASH);
    c.exDetails = v.details;
    c.exNBack = v.nBack;
    for (int i = 0; i < v.nBack && i < 4; i++) c.exBack[i] = v.back[i];
    c.about = true;   // P-2026-11-29.38
    c.deskIcons = g_settings.deskIcons;       // P-2026-11-29.40
    c.fcUndo = g_fcBox.p && g_fcBox.p->canUndo;   // P-2026-11-29.41 (peek: no game made for a menu)
    if (g_media) {                                 // P-2026-11-29.46
        c.wmpNow = g_media->pane == MediaCore::PANE_NOW;
        c.wmpActive = MediaCore::active(*g_media);
        c.wmpLoop = g_media->loop;
        c.wmpMute = g_media->mute;
        c.wmpAny = g_media->n > 0;
    }
    c.quickLaunch = g_settings.quickLaunch;
    c.props = true;   // P-2026-11-29.39
    c.calcClip = g_calcBox.p && g_calcBox.p->hasClip;
    c.calcGroup = g_calcBox.p && g_calcBox.p->group;
    c.tmMinOnUse = g_tmMinOnUse;
    c.tmSpeed = g_tmSpeed;
    int8_t rows[6];
    c.tmTask = g_taskMgrView.tab == 0 && g_taskMgrView.sel >= 0 && g_taskMgrView.sel < taskRows(rows);
    return c;
}

static void minesNewGame();

// ── P-2026-11-29.39: Thuộc tính (XP's Properties window) and Đặt làm hình nền ──
// The window shows [v]: its title / icon follow the object (set before it comes up), then it comes up (or repaints).
static void propsOpen(const Props::View& v) {
    g_props = v;
    char name[24] = "";
    XPCore::Icon icon = XPCore::ICON_PICTURES;
    if (v.kind == Props::K_PHOTO || v.kind == Props::K_TRASHED) {
        char f[16] = "";
        if (v.kind == Props::K_PHOTO) Photos::name(v.item, f, sizeof(f));
        else { ExplorerCore::Entry e; if (Trash::at(v.item, e)) { strncpy(f, e.name, sizeof(f)); f[sizeof(f) - 1] = 0; } }
        ExplorerCore::shownName(f, name, sizeof(name));
    } else if (v.kind == Props::K_PROGRAM) {
        strncpy_P(name, v.item == XPCore::PROG_CLAUDE ? PSTR("Claude") : v.item == XPCore::PROG_CODEX ? PSTR("Codex")
                        : v.item == XPCore::PROG_MINES ? PSTR("Dò mìn") : PSTR("Ảnh"), sizeof(name));
        icon = XPCore::progIcon(v.item);
        if (v.item == XPCore::PROG_PHOTO) icon = XPCore::ICON_PICTURES;
    } else if (v.kind == Props::K_BIN) {
        strncpy_P(name, PSTR("Thùng rác"), sizeof(name));
        icon = Trash::count() ? XPCore::ICON_TRASH_FULL : XPCore::ICON_TRASH;
    }
    if (v.kind == Props::K_TASKBAR) {   // XP's "Taskbar and Start Menu Properties" is too wide: "Thanh tác vụ"
        strncpy_P(XPCore::propsTitle(), PSTR("Thanh tác vụ"), 40);
        icon = XPCore::ICON_DISPLAY;
    } else {
        snprintf_P(XPCore::propsTitle(), 40, PSTR("Thuộc tính %s"), name);
    }
    XPCore::propsTitle()[39] = 0;
    XPCore::propsIcon() = icon;
    g_menu = Control::Menu();
    if (!strcmp(mainActiveChannelName(), "Props")) { drawActive(); Cursor::overlay(); }
    else mainShowChannel("Props");
}

// Áp dụng / OK: the taskbar's Hiện đồng hồ saved (the only thing the window changes).
static void propsApply() {
    if (!Props::dirty(g_props, g_settings.trayClock)) return;
    g_settings.trayClock = g_props.clock;
    Storage::save(g_settings);
    mainSettingsChanged();
}

// Đặt làm hình nền (XP: no question): the photo stretched over the desktop (Wallpaper::MODE_STRETCH, P-.43).
static void setWallpaperPhoto(int i) {
    char f[16];
    Photos::name(i, f, sizeof(f));
    if (!*f) return;
    g_settings.wallpaperMode = Wallpaper::MODE_STRETCH;
    g_settings.wallpaperPhoto = f;
    Storage::save(g_settings);
    mainSettingsChanged();
}

// A photo went to Thùng rác: when it was the wallpaper in the middle, the desktop goes back to Đồi xanh.
static void photoGone(const char* f) {
    if (g_settings.wallpaperMode != Wallpaper::MODE_STRETCH || strcmp(g_settings.wallpaperPhoto.c_str(), f)) return;
    g_settings.wallpaperMode = Wallpaper::MODE_HILLS;
    g_settings.wallpaperPhoto = "";
    Storage::save(g_settings);
    mainSettingsChanged();
}
// Trình quản lý tác vụ: task [i] of Ứng dụng to the front (Chuyển tới / Cửa sổ › Đưa lên trước); Thu nhỏ khi dùng →
// Trình quản lý tác vụ goes down to the taskbar (XP).
static void taskToFront(int p) {
    mainShowChannel(XPCore::progName(p));
    if (g_tmMinOnUse) Control::minimizeWindow(g_windows, XPCore::PROG_TASKMGR);
}

// An item of a drop-down chosen (the menu already gone): the window does it. True = the screen was repainted.
static bool dropDo(int prog, uint8_t label, int index) {
    using namespace Drop;
    if (label == L_CLOSE || label == L_EXIT || label == L_EXIT_TM) { closeShown(prog); return true; }
    if (label == L_HELPTOPICS || label == L_HELPSUPPORT) { helpOpen(helpPageOf(prog)); return true; }   // P-.42
    if (label == L_SORT_NAME || label == L_SORT_TYPE || label == L_SHOW_ICONS || label == L_QUICK) {   // P-.40
        if (label == L_SORT_NAME || label == L_SORT_TYPE) g_settings.deskSort = label == L_SORT_NAME ? 1 : 0;
        else if (label == L_SHOW_ICONS) g_settings.deskIcons = !g_settings.deskIcons;
        else g_settings.quickLaunch = !g_settings.quickLaunch;
        Storage::save(g_settings);
        mainSettingsChanged();
        return false;
    }
    if (label == L_ABOUT) {   // P-2026-11-29.38: the box over this window, its numbers read now
        g_about.prog = (int8_t)prog;
        g_about.heapKB = (uint16_t)(ESP.getFreeHeap() / 1024);
        g_about.fsFree = Photos::fsFree();
        g_about.fsTotal = Photos::fsTotal();
        g_about.upMin = millis() / 60000UL;
        XP::setHot(PointerCore::kHotNone);
        XPAbout::draw(g_about);
        return false;   // the menu's boxes repaint (the box drawn in them too)
    }
    if (prog == XPCore::PROG_MEDIA) return mediaMenu(label) && false;   // P-2026-11-29.46 (each repaints itself)
    if (prog == XPCore::PROG_EXPLORER) {
        ExplorerCore::View v = g_explorerView;   // if-chains: a switch's jump table would sit in RAM
        if (label == L_OPEN) {
            if (v.place != ExplorerCore::PLACE_PHOTOS || v.sel < 0) return false;
            explorerOpenPhoto(v);
            return true;
        }
        if (label == L_RESTORE) { v.sel = -1; mainSetExplorer(v, "restore"); return true; }   // XP: no question
        if (label == L_DELETE) {
            v.confirm = v.place == ExplorerCore::PLACE_TRASH ? ExplorerCore::CONFIRM_PURGE : ExplorerCore::CONFIRM_DELETE;
            mainSetExplorer(v, "");
            return true;
        }
        if (label == L_THUMBS || label == L_DETAILS) {
            v.details = label == L_DETAILS;
            v.top = 0;
            if (v.sel >= 0) v = ExplorerCore::move(v, 0, 0, Photos::total());   // the chosen file in sight
            mainSetExplorer(v, "");
            return true;
        }
        if (label == L_REFRESH) { drawActive(); Cursor::overlay(); return true; }
        if (label == L_PROPS && v.sel >= 0) {   // P-2026-11-29.39
            propsOpen(v.place == ExplorerCore::PLACE_TRASH ? Props::trashed(v.sel) : Props::photo(v.sel));
            return true;
        }
        if (label >= L_PLACE0 && label <= L_PLACE4) {   // ▾ Quay lại: item [index] = [index] + 1 places back
            for (int i = 0; i <= index; i++) v = ExplorerCore::goBack(v);
            mainSetExplorer(v, "");
            return true;
        }
        return false;
    }
    if (prog == XPCore::PROG_NOTE && label == L_OPENDOTS) {
        g_note.open = true;
        g_note.sel = 0;
        drawActive();
        Cursor::overlay();
        return true;
    }
    if (prog == XPCore::PROG_SOL && label == L_NEWGAME) { solDeal(); drawActive(); Cursor::overlay(); return true; }
    if (prog == XPCore::PROG_MINES && label == L_NEWGAME) { minesNewGame(); return false; }
    if (prog == XPCore::PROG_FREECELL && (label == L_NEWGAME || label == L_REPLAY || label == L_UNDO)) {   // P-.41
        if (label == L_UNDO) FreeCell::undo(g_fc);
        else fcDeal(label == L_REPLAY ? g_fc.number : 0);
        drawActive();
        Cursor::overlay();
        return true;
    }
    if (prog == XPCore::PROG_CALC) {   // P-2026-11-29.37 XP-Calc-MenuEdit / -MenuView
        if (label == L_COPY) CalcCore::copy(g_calc);
        else if (label == L_PASTE) CalcCore::paste(g_calc);
        else if (label == L_GROUP) g_calc.group = !g_calc.group;
        else return false;
        mainSetCalc(CalcCore::viewOf(g_calc, CalcCore::KEY_NONE));
        return false;
    }
    if (prog == XPCore::PROG_TASKMGR) {   // XP-TM-MenuOptions / -MenuView / -MenuWindow
        if (label == L_MINONUSE) { g_tmMinOnUse = !g_tmMinOnUse; return false; }
        if (label == L_REFRESHNOW) { g_perfNow = true; return false; }
        if (label >= L_HIGH && label <= L_PAUSED) { g_tmSpeed = (uint8_t)(label - L_HIGH); return false; }
        int8_t rows[6];
        const int n = taskRows(rows), sel = g_taskMgrView.sel;
        if (g_taskMgrView.tab != 0 || sel < 0 || sel >= n) return false;
        if (label == L_MINIMIZE) {   // the task goes down to the taskbar; Trình quản lý tác vụ stays
            Control::minimizeWindow(g_windows, rows[sel]);
            drawActive();
            Cursor::overlay();
            return true;
        }
        if (label == L_FRONT) { taskToFront(rows[sel]); return true; }
    }
    return false;
}

// Explorer opened at [place] (desktop icon, Start, the bin's menu): the window already open goes there (its
// history keeps the place left, as XP's Quay lại); a new window starts with no history.
static void explorerAt(uint8_t place) {
    if (Control::isOpen(g_windows, XPCore::PROG_EXPLORER)) {
        g_explorerView = ExplorerCore::go(g_explorerView, place);
    } else {
        g_explorerView = ExplorerCore::View();
        g_explorerView.place = place;
    }
}

static void explorerOpenPhoto(ExplorerCore::View v) {
    if (mainSetExplorer(v, "open")) mainShowChannel("Photo");
}
// P-2026-11-29.44: Lên — Tài liệu của tôi / Kết nối mạng go up to Màn nền (the desktop: the window closes), the
// others one place up (Ảnh của tôi → Tài liệu của tôi).
static void explorerUp(const ExplorerCore::View& v) {
    if (ExplorerCore::upToDesktop(v.place)) closeShown(XPCore::PROG_EXPLORER);
    else mainSetExplorer(ExplorerCore::goUp(v), "");
}
// A row of Tài liệu của tôi / Kết nối mạng opened (double click, Enter): Ảnh của tôi → there; Ghi chú → the Ghi chú
// window with its Mở box (XP opens the folder; here the notes are its files); Kết nối không dây → Trạng thái kết nối.
static void prepareSta(WiFiMode_t mode);
// P-2026-11-29.44: Trạng thái kết nối on tab [t].
static void netStatTab(uint8_t t) {
    g_netStat.tab = t;
    g_netStat.hot = -1;
    if (onScreen(XPCore::PROG_NETSTAT)) { drawActive(); Cursor::overlay(); }
}
// Hỗ trợ › Sửa chữa (as XP's Repair): the Wi-Fi drops and joins again in place — the same full RF reset as the
// watchdog's, never ESP.restart() (it would strand the device in AP mode). The window shows Chưa kết nối, then Đã kết nối.
static void wifiRepair() {
    if (g_apMode) return;
    Serial.println(F("[wifi] repair (Trạng thái kết nối)"));
    g_wifiSince = 0;
    prepareSta(WIFI_STA);
    WiFi.begin(g_settings.wifiSSID.c_str(), g_settings.wifiPass.c_str());
}
static void mediaPlay(int i);
static MediaCore::State& media();
static bool mediaList();
static void explorerOpenRow(ExplorerCore::View v) {
    if (v.place == ExplorerCore::PLACE_NET) { mainSetExplorer(v, ""); mainShowChannel("NetStatus"); return; }
    if (v.place == ExplorerCore::PLACE_VIDEOS) {   // P-2026-11-29.46: Media Player plays it
        if (!g_media || v.sel < 0 || v.sel >= g_media->n) return;
        mainSetExplorer(v, "");
        const int i = v.sel;
        if (!mainShowChannel("Media")) return;
        mediaPlay(i);
        return;
    }
    if (v.sel == 0) { mainSetExplorer(ExplorerCore::go(v, ExplorerCore::PLACE_PHOTOS), ""); return; }
    if (v.sel == 1) {   // P-2026-11-29.46: Video của tôi — the app's list
        if (!g_media || !g_media->listed) mediaList();
        mainSetExplorer(ExplorerCore::go(v, ExplorerCore::PLACE_VIDEOS), "");
        return;
    }
    mainSetExplorer(v, "");
    if (!mainShowChannel("Note")) return;   // Ghi chú is in Giải trí: off → nothing (as a missing program)
    g_note.open = true;
    g_note.sel = 0;
    if (!strcmp(mainActiveChannelName(), "Note") && !g_contentDue) { drawActive(); Cursor::overlay(); }
}
static uint32_t g_altCommitAt = 0;

// Stage 4: Dò mìn's game drawn (the channel repaints only the changed cells).
static void minesShow() { mainSetMines(Mines::viewOf(g_minesGame, millis())); }
static void minesNewGame() { g_minesGame = Mines::Game(); minesShow(); }   // Trò chơi › Ván mới = the face (XP)

// ── P-2026-11-29.45: Chạy... (XP's Run box) and Kết quả tìm kiếm ──
static void showMenu(XPCore::MenuKind k, bool all);
static_assert(RunCore::K_TAB == InputCore::KEY_TAB && RunCore::K_BACKSPACE == InputCore::KEY_BACKSPACE
              && RunCore::K_F4 == InputCore::KEY_F4, "RunCore / SearchCore keys are InputCore's numbers");

// The programs a search / a Run command finds by their window title (installed ones only).
static const int8_t kNamedProgs[] PROGMEM = {
    XPCore::PROG_CLAUDE, XPCore::PROG_CODEX, XPCore::PROG_AI, XPCore::PROG_TREND, XPCore::PROG_AGENTS,
    XPCore::PROG_PHOTO, XPCore::PROG_WEATHER, XPCore::PROG_CLOCK, XPCore::PROG_MINES, XPCore::PROG_CALC,
    XPCore::PROG_SOL, XPCore::PROG_NOTE, XPCore::PROG_FREECELL, XPCore::PROG_TASKMGR, XPCore::PROG_CONTROL,
    XPCore::PROG_HELP, XPCore::PROG_MEDIA,
};
static constexpr int kNamedN = sizeof(kNamedProgs);

// /run.txt (rule P-2026-11-29.45): ≤ 5 commands, newest first, read when the box opens.
static void runReadHistory(RunCore::Box& b) {
    b.nh = 0;
    File f = LittleFS.open(F("/run.txt"), "r");
    if (!f) return;
    char buf[RunCore::kHist * TextField::kBytes + 8];
    const size_t n = f.read((uint8_t*)buf, sizeof(buf) - 1);
    f.close();
    buf[n] = 0;
    RunCore::readHistory(b, buf);
}
static void runSaveHistory(const RunCore::Box& b) {
    char buf[RunCore::kHist * TextField::kBytes + 8];
    const size_t n = RunCore::historyText(b, buf, sizeof(buf));
    File f = LittleFS.open(F("/run.txt"), "w");
    if (!f) return;
    f.write((const uint8_t*)buf, n);
    f.close();
}

// Start › Chạy... (Windows+R): the box with the last command selected (XP), over what is on screen.
static void runOpen() {
    if (!g_run) {
        g_run = new (std::nothrow) RunCore::Box;
        if (!g_run) return;
        TextField::clear(g_run->f);
        runReadHistory(*g_run);
    }
    RunCore::open(*g_run);
    caretReset();
    if (g_menu.kind != XPCore::MENU_NONE) { showMenu(XPCore::MENU_NONE, false); return; }   // Start goes: the screen + the box
    if (runShown()) { XPRun::draw(*g_run); Cursor::overlay(); }
}
// The box goes: only its area repaints (and its list's).
static void runClose() {
    const int lb = runListBottom();
    delete g_run;
    g_run = nullptr;
    const int bottom = lb > RunCore::kY + RunCore::kH ? lb : RunCore::kY + RunCore::kH;
    repaintRect(RunCore::kX, RunCore::kY, RunCore::kW, bottom - RunCore::kY);
    Cursor::overlay();
}
// OK / Enter: the command opens its program (the box goes, the command is remembered), else XP's "not found" box.
static void runExec() {
    char cmd[TextField::kBytes], q[TextField::kBytes];
    memcpy(cmd, g_run->f.s, sizeof(cmd));
    RunCore::normalize(cmd, q, sizeof(q));
    RunCore::Target t{XPCore::PROG_NONE, -1};
    int photo = -1;
    bool found = RunCore::lookup(q, t);
    for (int i = 0; !found && i < kNamedN; i++) {   // a program's window title ("thời tiết", "xem ảnh")
        const int8_t p = (int8_t)pgm_read_byte(&kNamedProgs[i]);
        char f[48];
        Utf8::fold(XPCore::frameOf(XPCore::progName(p)).title, f, sizeof(f));
        if (!strcmp(f, q)) { t.prog = p; t.arg = -1; found = true; }
    }
    for (int i = 0; !found && i < Photos::total(); i++) {   // a photo's name (p3.jpg, mau1.jpg)
        char file[16], shown[24], f[24];
        Photos::name(i, file, sizeof(file));
        ExplorerCore::shownName(file, shown, sizeof(shown));
        Utf8::fold(shown, f, sizeof(f));
        if (!strcmp(f, q)) { photo = i; found = true; break; }
        Utf8::fold(file, f, sizeof(f));
        if (!strcmp(f, q)) { photo = i; found = true; }
    }
    // A program of a pack that is off is not there (XP: not found).
    if (found && photo < 0 && !progInstalled(t.prog)) found = false;
    if (found && photo >= 0 && !progInstalled(XPCore::PROG_PHOTO)) found = false;
    if (!found) {
        const int lb = runListBottom();
        g_run->err = true;
        g_run->list = -1;
        const int bottom = lb > RunCore::kY + RunCore::kH ? lb : RunCore::kY + RunCore::kH;
        repaintRect(RunCore::kX, RunCore::kY, RunCore::kW, bottom - RunCore::kY);
        Cursor::overlay();
        return;
    }
    char keep[TextField::kBytes];   // what is remembered: the text as typed, without outer spaces
    const char* s = cmd;
    while (*s == ' ') s++;
    Utf8::copy(keep, sizeof(keep), s);
    for (size_t l = strlen(keep); l && keep[l - 1] == ' ';) keep[--l] = 0;
    RunCore::remember(*g_run, keep);
    runSaveHistory(*g_run);
    delete g_run;
    g_run = nullptr;
    if (photo >= 0) {
        chPhotoShowIndex(photo);
        if (!mainShowChannel("Photo")) { drawActive(); Cursor::overlay(); }
        return;
    }
    applyClick(InputCore::act(InputCore::ACT_OPEN, t.prog, t.arg));   // installed (above): it draws, the box gone
}
// What a click / key did to the box.
static void runAfter(RunCore::Do d, int listWas, bool emptyWas) {
    if (!g_run) return;
    switch (d) {
        case RunCore::DO_FIELD: {
            caretReset();
            XPRun::field(*g_run, true);
            if (RunCore::empty(*g_run) != emptyWas) XPRun::okButton(*g_run);
            if (RunCore::listH(*g_run) < listWas) repaintRect(RunCore::kFieldX, RunCore::kListY, RunCore::kFieldW, listWas);
            else XPRun::list(*g_run);
            Cursor::overlay();
            break;
        }
        case RunCore::DO_RUN: runExec(); break;
        case RunCore::DO_CLOSE: runClose(); break;
        case RunCore::DO_ERR_CLOSE:
            RunCore::errClosed(*g_run);
            caretReset();
            repaintRect(RunCore::kErrX, RunCore::kErrY, RunCore::kErrW, RunCore::kErrH);
            Cursor::overlay();
            break;
        default: break;
    }
}

// The Search window on screen with nothing over it.
static bool searchOnScreen() {
    return g_search && onScreen(XPCore::PROG_SEARCH) && !runShown() && !aboutShown();
}
// Tìm: the name's part in Ảnh của tôi, Thùng rác, Ghi chú, then the programs (XP's order of the places).
static void searchRun() {
    SearchCore::State& s = *g_search;
    char q[TextField::kBytes];
    memcpy(q, s.f.s, sizeof(q));
    SearchCore::begin(s);
    char file[16], name[40];
    for (int i = 0; i < Photos::total(); i++) {
        Photos::name(i, file, sizeof(file));
        ExplorerCore::shownName(file, name, sizeof(name));
        if (SearchCore::matches(name, q)) SearchCore::add(s, SearchCore::K_PHOTO, (uint8_t)i, name);
    }
    for (int i = 0; i < Trash::count(); i++) {
        ExplorerCore::Entry e;
        if (!Trash::at(i, e)) continue;
        ExplorerCore::shownName(e.name, name, sizeof(name));
        if (SearchCore::matches(name, q)) SearchCore::add(s, SearchCore::K_TRASH, (uint8_t)i, name);
    }
    Notes::Info notes[Notes::kMaxFiles];
    const int nn = Notes::list(notes, Notes::kMaxFiles);
    for (int i = 0; i < nn; i++) {
        snprintf_P(name, sizeof(name), PSTR("%s.txt"), notes[i].name);
        if (SearchCore::matches(name, q)) SearchCore::add(s, SearchCore::K_NOTE, (uint8_t)i, name);
    }
    for (int i = 0; i < kNamedN; i++) {
        const int8_t p = (int8_t)pgm_read_byte(&kNamedProgs[i]);
        if (!progInstalled(p)) continue;
        const char* title = XPCore::frameOf(XPCore::progName(p)).title;
        if (SearchCore::matches(title, q)) SearchCore::add(s, SearchCore::K_PROG, (uint8_t)p, title);
    }
    if (onScreen(XPCore::PROG_SEARCH)) { chSearchList(); Cursor::overlay(); }
}
// A row opened (double click / Enter): as Explorer would open it.
static void searchOpenHit() {
    const SearchCore::State& s = *g_search;
    if (s.sel < 0 || s.sel >= s.n) return;
    const SearchCore::Hit h = s.hits[s.sel];
    switch (h.kind) {
        case SearchCore::K_PHOTO:
            if (h.idx < Photos::total()) { chPhotoShowIndex(h.idx); mainShowChannel("Photo"); }
            break;
        case SearchCore::K_TRASH:   // Explorer › Thùng rác with that file selected
            explorerAt(ExplorerCore::PLACE_TRASH);
            g_explorerView.sel = (int8_t)h.idx;
            mainShowChannel("Explorer");
            break;
        case SearchCore::K_NOTE: {  // Ghi chú with that note
            Notes::Info notes[Notes::kMaxFiles];
            const int nn = Notes::list(notes, Notes::kMaxFiles);
            if (h.idx >= nn || !mainShowChannel("Note")) break;
            strncpy(g_note.file, notes[h.idx].name, sizeof(g_note.file) - 1);
            g_note.file[sizeof(g_note.file) - 1] = 0;
            g_note.top = 0;
            g_note.open = false;
            if (!g_contentDue) { drawActive(); Cursor::overlay(); }
            break;
        }
        default:
            applyClick(InputCore::act(InputCore::ACT_OPEN, h.idx, h.idx == XPCore::PROG_EXPLORER ? 0 : -1));
    }
}
static void searchDo(SearchCore::Do d) {
    if (!searchOnScreen()) return;
    switch (d) {
        case SearchCore::DO_FIELD: caretReset(); chSearchField(); Cursor::overlay(); break;
        case SearchCore::DO_LIST:  caretReset(); chSearchList(); Cursor::overlay(); break;
        case SearchCore::DO_FIND:  searchRun(); break;
        case SearchCore::DO_OPEN:  searchOpenHit(); break;
        default: break;
    }
}
// Typed text (R-DK-34): into the box that has the caret — the Run box, else the Search window's field.
static void typeText(const char* t, int n) {
    if (n <= 0) return;
    if (runShown() && g_menu.kind == XPCore::MENU_NONE) {
        const int lw = RunCore::listH(*g_run);
        const bool ew = RunCore::empty(*g_run);
        runAfter(RunCore::text(*g_run, t, n), lw, ew);
    } else if (searchOnScreen()) {
        searchDo(SearchCore::text(*g_search, t, n));
    } else if ((mediaOnScreen() || mediaFullOnScreen()) && n == 1 && t[0] == ' ' && !g_media->box) {
        const MediaCore::State& s = *g_media;   // XP: Space = Phát / Tạm dừng
        if (s.cur < 0 || s.play == MediaCore::ST_STOPPED || s.play == MediaCore::ST_ENDED)
            mediaPlay(s.cur >= 0 ? s.cur : s.sel >= 0 ? s.sel : 0);
        else mediaDo(MediaCore::act(MediaCore::DO_TOGGLE));
    }
}

// ── P-2026-11-29.46: Windows Media Player (the videos on the phone; media_core.h / media_net.cpp) ──
// The state (~750 B) and the last frame (≤ 10 KB) live on the heap only while Media Player / Video của tôi is open.

MediaCore::State* mainMedia() { return g_media; }
const uint8_t* mainMediaFrame(size_t& len) { len = g_frameLen; return g_frame; }
bool mainMediaBar() { return g_mediaBar; }
int mainVideoCount() { return g_videoCount; }
bool mainMediaPlaying() { return g_media && MediaCore::active(*g_media); }

static MediaCore::State& media() {
    if (!g_media) {
        g_media = new (std::nothrow) MediaCore::State;   // ~750 B; a failure here means the heap is gone anyway
        MediaCore::reset(*g_media);
    }
    return *g_media;
}
static void mediaFrameDrop() { free(g_frame); g_frame = nullptr; g_frameLen = 0; }
// The app's list (3 s at most): false = no answer (the "Không kết nối được" box).
static bool mediaList() {
    MediaCore::State& s = media();
    const bool ok = MediaNet::ready() && MediaNet::list(s);
    if (ok) g_videoCount = (int8_t)s.n;
    return ok;
}
static bool mediaOnScreen() {
    return g_media && onScreen(XPCore::PROG_MEDIA) && !runShown() && !aboutShown();
}
static bool mediaFullOnScreen() {
    return g_media && g_media->full && !strcmp(mainActiveChannelName(), "MediaFull");
}
static void mediaRedraw() {
    if (mediaOnScreen() || mediaFullOnScreen()) { drawActive(); Cursor::overlay(); }
}
// The app did not answer: XP's box (the video stops on the device's side).
static void mediaNoPhone() {
    MediaCore::State& s = media();
    s.box = MediaCore::BOX_NOPHONE;
    if (MediaCore::active(s)) s.play = MediaCore::ST_STOPPED;
    MediaNet::hangUp();
    if (s.full) { s.full = false; mainShowChannel("Media"); return; }
    mediaRedraw();
}
// Media Player opens (XP: on Thư viện unless something plays).
static void mediaOpen() {
    MediaCore::State& s = media();
    if (!mediaList()) s.box = MediaCore::BOX_NOPHONE;
    s.pane = MediaCore::active(s) ? MediaCore::PANE_NOW : MediaCore::PANE_LIBRARY;
}
static void mediaPlay(int i) {
    MediaCore::State& s = media();
    if (i < 0 || i >= s.n) return;
    if (!MediaNet::cmd("play", s.items[i].id)) { mediaNoPhone(); return; }
    s.cur = s.sel = (int8_t)i;
    s.play = MediaCore::ST_BUFFER;
    s.buffer = 0;
    s.posMs = 0;
    s.durMs = (uint32_t)s.items[i].secs * 1000;
    s.pane = MediaCore::PANE_NOW;
    g_frameAt = 0;
    g_frameFails = 0;
    mediaFrameDrop();
    if (onScreen(XPCore::PROG_MEDIA) || s.full) mediaRedraw();
    else mainShowChannel("Media");
}
// One frame from the app (main loop, ~10 a second while it plays and shows; once after a stop / seek).
static void mediaPump(uint32_t now) {
    if (!g_media || g_media->box || (int32_t)(now - g_frameAt) < 0) return;
    MediaCore::State& s = *g_media;
    const bool shown = (mediaOnScreen() && s.pane == MediaCore::PANE_NOW) || mediaFullOnScreen();
    if (s.cur < 0) return;
    if (!shown || g_menu.kind != XPCore::MENU_NONE) {
        // Not drawn (Thư viện, minimized, a menu / a card over it): a heartbeat once a second while it plays, so the
        // phone does not take the device for lost (app R-VD-6); quiet when it misses.
        if (!MediaCore::active(s)) return;
        g_frameAt = now + 1000;
        uint8_t* none = nullptr;
        size_t n = 0;
        MediaNet::frame(s, none, n, true);
        free(none);
        return;
    }
    // Paused / stopped: ask once a second (the phone may play on — its ▶, its notification); a miss then is quiet.
    const bool idle = !MediaCore::active(s);
    g_frameAt = now + (idle ? 1000 : MediaCore::kFrameMs);
    const MediaCore::State was = s;
    uint8_t* buf = nullptr;
    size_t len = 0;
    const int r = MediaNet::frame(s, buf, len);
    if (r < 0) {
        if (!idle && ++g_frameFails >= 3) mediaNoPhone();
        return;
    }
    if (idle && !MediaCore::active(s) && was.play == s.play && was.posMs == s.posMs && was.cur == s.cur) {
        free(buf);   // nothing new (the same paused picture): no repaint
        return;
    }
    g_frameFails = 0;
    if (r == 1) { mediaFrameDrop(); g_frame = buf; g_frameLen = len; s.hasFrame = true; }
    if (s.play == MediaCore::ST_ERROR) {
        s.box = MediaCore::BOX_ERROR;
        s.play = MediaCore::ST_STOPPED;
        MediaNet::hangUp();
        if (s.full) { s.full = false; mainShowChannel("Media"); } else mediaRedraw();
        return;
    }
    if (s.play == MediaCore::ST_ENDED) { s.play = MediaCore::ST_STOPPED; MediaNet::hangUp(); }
    char a[24], b[24];
    MediaCore::timeText(was, a, sizeof(a));
    MediaCore::timeText(s, b, sizeof(b));
    if (mediaFullOnScreen()) {
        chMediaFullFrame(r == 1);
    } else {
        chMediaFrame(r == 1 || (was.play == MediaCore::ST_BUFFER) != (s.play == MediaCore::ST_BUFFER)
                         || (s.play == MediaCore::ST_BUFFER && was.buffer != s.buffer),
                     strcmp(a, b) || was.play != s.play || was.buffer != s.buffer,
                     MediaCore::seekThumbX(was) != MediaCore::seekThumbX(s),
                     was.play != s.play, was.cur != s.cur);
    }
    Cursor::overlay();
}
static void mediaDo(const MediaCore::Act& a) {
    if (!g_media) return;
    MediaCore::State& s = *g_media;
    using namespace MediaCore;
    if (a.what == DO_PANE) { mediaRedraw(); return; }
    if (a.what == DO_LIST) { if (mediaOnScreen()) { chMediaList(); Cursor::overlay(); } return; }
    if (a.what == DO_PLAY) { mediaPlay(a.arg); return; }
    if (a.what == DO_TOGGLE) {
        const bool on = active(s);
        if (!MediaNet::cmd(on ? "pause" : "resume")) { mediaNoPhone(); return; }
        s.play = on ? ST_PAUSED : ST_PLAYING;
        g_frameAt = 0;
        if (mediaFullOnScreen()) chMediaFullBar(g_mediaBar);
        else if (mediaOnScreen()) chMediaFrame(false, true, false, true, false);
        Cursor::overlay();
        return;
    }
    if (a.what == DO_STOP) {
        if (!MediaNet::cmd("stop")) { mediaNoPhone(); return; }
        s.play = ST_STOPPED;
        s.posMs = 0;
        MediaNet::hangUp();
        if (s.full) { s.full = false; mainShowChannel("Media"); return; }
        if (mediaOnScreen()) chMediaFrame(false, true, true, true, false);
        Cursor::overlay();
        return;
    }
    if (a.what == DO_SEEK) {
        if (!MediaNet::cmd("seek", -1, (int32_t)a.ms)) { mediaNoPhone(); return; }
        s.posMs = a.ms;
        g_frameAt = 0;
        if (mediaFullOnScreen()) chMediaFullBar(g_mediaBar);
        else if (mediaOnScreen()) chMediaFrame(false, true, true, false, false);
        Cursor::overlay();
        return;
    }
    if (a.what == DO_VOL) {
        const bool ok = MediaNet::cmd("vol", -1, -1, s.vol) && MediaNet::cmd("mute", -1, -1, -1, s.mute ? 1 : 0);
        if (!ok) { mediaNoPhone(); return; }
        if (mediaOnScreen()) { chMediaFrame(false, false, false, true, false); Cursor::overlay(); }
        return;
    }
    if (a.what == DO_FULL) {   // XP: Toàn màn hình — the picture ×1.5, no taskbar
        s.full = !s.full;
        g_mediaBar = false;
        mainShowChannel(s.full ? "MediaFull" : "Media");
        Cursor::overlay();
        return;
    }
    if (a.what == DO_RETRY) {
        s.box = BOX_NONE;
        if (!mediaList()) s.box = BOX_NOPHONE;
        mediaRedraw();
        return;
    }
    if (a.what == DO_BOX_CLOSE) { s.box = BOX_NONE; mediaRedraw(); return; }
}
// POST /api/media {play: id} (app R-VD-7): the app plays video [id] — Media Player shows it (no play command back).
bool mainMediaShow(int id) {
    if (g_apMode || g_power.p != Control::POWER_ON) return false;
    const bool open = Control::isOpen(g_windows, XPCore::PROG_MEDIA);
    if (!mainShowChannel("Media")) return false;   // Giải trí off → no Media Player
    MediaCore::State& s = media();
    if (open && !s.listed) mediaList();
    if (MediaCore::indexOf(s, (uint16_t)id) < 0) mediaList();   // a video added since
    const int i = MediaCore::indexOf(s, (uint16_t)id);
    if (i < 0) return false;
    s.box = MediaCore::BOX_NONE;
    s.cur = s.sel = (int8_t)i;
    s.play = MediaCore::ST_BUFFER;
    s.posMs = 0;
    s.durMs = (uint32_t)s.items[i].secs * 1000;
    s.pane = MediaCore::PANE_NOW;
    g_frameAt = 0;
    g_frameFails = 0;
    mediaFrameDrop();
    mediaRedraw();
    return true;
}

// Media Player's menus (XP-Drop).
static bool mediaMenu(uint8_t label) {
    using namespace Drop;
    MediaCore::State& s = media();
    if (label == L_OPENLIB || label == L_LIBRARY) { s.pane = MediaCore::PANE_LIBRARY; return true; }
    if (label == L_NOWPLAYING) { s.pane = MediaCore::PANE_NOW; return true; }
    if (label == L_FULLSCREEN) { mediaDo(MediaCore::act(MediaCore::DO_FULL)); return true; }
    if (label == L_PAUSE || label == L_PLAY) {
        if (s.cur < 0 || s.play == MediaCore::ST_STOPPED || s.play == MediaCore::ST_ENDED)
            mediaPlay(s.cur >= 0 ? s.cur : s.sel >= 0 ? s.sel : 0);
        else mediaDo(MediaCore::act(MediaCore::DO_TOGGLE));
        return true;
    }
    if (label == L_STOP) { if (s.cur >= 0) mediaDo(MediaCore::act(MediaCore::DO_STOP)); return true; }
    if (label == L_PREV || label == L_NEXT) {
        const int i = MediaCore::neighbour(s, label == L_PREV ? -1 : 1);
        if (i >= 0) mediaPlay(i);
        return true;
    }
    if (label == L_REPEAT) {
        s.loop = !s.loop;
        if (!MediaNet::cmd("loop", -1, -1, -1, s.loop ? 1 : 0)) mediaNoPhone();
        return true;
    }
    if (label == L_VOLUP || label == L_VOLDOWN || label == L_MUTE) {
        if (label == L_MUTE) s.mute = !s.mute;
        else {
            const int v = s.vol + (label == L_VOLUP ? MediaCore::kVolStep : -MediaCore::kVolStep);
            s.vol = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
            s.mute = false;
        }
        mediaDo(MediaCore::act(MediaCore::DO_VOL));
        return true;
    }
    return false;
}

// Stage 4: a click inside Ngày và Giờ / Dò mìn (was the app's clock_rules / mines_rules).
static void insideClick(const InputCore::Action& a) {
    if (cplClick(a) || solNoteClick(a) || photoClick(a)) return;
    if (a.prog == XPCore::PROG_MINES) {
        auto rnd = [](int n) { return (int)(RANDOM_REG32 % (uint32_t)n); };
        if (a.arg == 0 && Mines::faceAt(a.x, a.y)) g_minesGame = Mines::Game();
        else {
            const int cell = Mines::cellAt(a.x, a.y);
            if (cell < 0) return;
            if (a.arg) Mines::flag(g_minesGame, cell);
            else Mines::reveal(g_minesGame, cell, millis(), rnd);
        }
        minesShow();
        return;
    }
    if (a.prog == XPCore::PROG_TASKMGR) {
        int8_t rows[6];
        const int n = taskRows(rows);
        Perf::View v = g_taskMgrView;
        const Perf::Hit h = Perf::hitAt(a.x, a.y, v.tab, n);
        if (h.kind == Perf::HIT_TAB) { v.tab = (uint8_t)h.value; mainSetTaskMgr(v); }
        else if (h.kind == Perf::HIT_ROW) { v.sel = h.value; mainSetTaskMgr(v); drawActive(); }
        else if (h.kind == Perf::HIT_END && v.sel >= 0 && v.sel < n) {
            const int p = rows[v.sel];
            v.sel = -1;
            mainSetTaskMgr(v);
            Control::removeWindow(g_windows, p);   // another window than the one on screen: only the list
            drawActive();
        } else if (h.kind == Perf::HIT_SWITCH && v.sel >= 0 && v.sel < n) {
            taskToFront(rows[v.sel]);   // P-2026-11-29.37: Thu nhỏ khi dùng
        }
        return;
    }
    if (a.prog == XPCore::PROG_DISPLAY) {
        const DisplayCore::Saved sv = displaySaved();
        const DisplayCore::Hit h = DisplayCore::hitAt(g_displayView, sv, Wallpaper::present(), a.x, a.y);
        switch (h.kind) {
            case DisplayCore::HIT_NONE: return;
            case DisplayCore::HIT_OK: displaySave(); closeShown(XPCore::PROG_DISPLAY); return;
            case DisplayCore::HIT_CANCEL: closeShown(XPCore::PROG_DISPLAY); return;
            case DisplayCore::HIT_APPLY: displaySave(); return;
            default: mainSetDisplay(DisplayCore::edit(g_displayView, sv, h)); return;
        }
    }
    if (a.prog == XPCore::PROG_CALC) {
        const int k = CalcCore::keyAt(a.x, a.y);
        if (k >= 0) calcPress(k);
        return;
    }
    if (a.prog == XPCore::PROG_HELP) {    // P-2026-11-29.42: Quay lại / Tiến / Mục lục, the scroll bar, a link
        if (a.arg == 1) return;
        const Help::Hit h = chHelpHit(a.x, a.y);
        switch (h.kind) {
            case Help::HIT_BACK: helpChanged(Help::goBack(g_help)); return;
            case Help::HIT_FORWARD: helpChanged(Help::goForward(g_help)); return;
            case Help::HIT_CONTENTS: helpChanged(Help::go(g_help, Help::P_CONTENTS)); return;
            case Help::HIT_LINK: helpChanged(Help::go(g_help, (uint8_t)h.value)); return;
            case Help::HIT_SCROLL: {
                const Help::View v = Help::scrollBy(g_help, h.value, chHelpHeight());
                if (v.scroll != g_help.scroll) helpChanged(v);
                return;
            }
            default: return;
        }
    }
    if (a.prog == XPCore::PROG_PROPS) {   // P-2026-11-29.39: OK / Hủy / Áp dụng / Thêm / gỡ... / ☐ Hiện đồng hồ
        if (a.arg == 1) return;
        switch (Props::hitAt(g_props, g_settings.trayClock, a.x, a.y)) {
            case Props::HIT_OK: propsApply(); closeShown(XPCore::PROG_PROPS); return;
            case Props::HIT_CANCEL: closeShown(XPCore::PROG_PROPS); return;
            case Props::HIT_APPLY: propsApply(); drawActive(); Cursor::overlay(); return;
            case Props::HIT_ADDREMOVE: mainShowChannel("AddRemove"); return;
            case Props::HIT_CLOCK: g_props.clock = !g_props.clock; drawActive(); Cursor::overlay(); return;
            default: return;
        }
    }
    if (a.prog == XPCore::PROG_SEARCH) {    // P-2026-11-29.45
        if (g_search && a.arg == 0) searchDo(SearchCore::click(*g_search, a.x, a.y, a.dbl));
        return;
    }
    if (a.prog == XPCore::PROG_MEDIA) {     // P-2026-11-29.46
        if (g_media && a.arg == 0) mediaDo(MediaCore::click(*g_media, a.x, a.y, a.dbl));
        return;
    }
    if (a.prog == XPCore::PROG_NETSTAT) {   // P-2026-11-29.44: the tabs, Đóng, Sửa chữa
        const NetStat::Hit h = NetStat::hitAt(g_netStat, a.x, a.y);
        if (h.kind == NetStat::HIT_TAB && h.value != g_netStat.tab) netStatTab((uint8_t)h.value);
        else if (h.kind == NetStat::HIT_CLOSE) closeShown(XPCore::PROG_NETSTAT);
        else if (h.kind == NetStat::HIT_REPAIR) wifiRepair();
        return;
    }
    if (a.prog == XPCore::PROG_EXPLORER) {
        ExplorerCore::View v = g_explorerView;
        const ExplorerCore::Hit h = ExplorerCore::hitAt(v, a.x, a.y, v.place == ExplorerCore::PLACE_VIDEOS
                                                                     ? (g_media ? g_media->n : 0) : Photos::total(),
                                                        Trash::count());
        if (a.arg == 1) {   // P-2026-11-29.33: right click on a file = it is selected + its menu at the point (XP)
            if (h.kind != ExplorerCore::HIT_ITEM || h.value < 0
                || (v.place != ExplorerCore::PLACE_PHOTOS && v.place != ExplorerCore::PLACE_TRASH)) return;
            if (v.sel != h.value) { v.sel = h.value; mainSetExplorer(v, ""); }
            Control::Menu m;
            m.kind = v.place == ExplorerCore::PLACE_PHOTOS ? XPCore::MENU_FILE_PHOTO : XPCore::MENU_FILE_TRASH;
            m.x = a.x;
            m.y = a.y;
            m.prog = XPCore::PROG_EXPLORER;
            mainSetMenu(m);
            return;
        }
        switch (h.kind) {
            case ExplorerCore::HIT_OPEN_DOCS:   // P-2026-11-29.44: Máy tính › Thư mục › Tài liệu của tôi
                if (a.dbl) mainSetExplorer(ExplorerCore::go(v, ExplorerCore::PLACE_DOCS), "");
                return;
            // P-2026-11-29.36: XP's Standard Buttons — one click each.
            case ExplorerCore::HIT_BACK: mainSetExplorer(ExplorerCore::goBack(v), ""); return;
            case ExplorerCore::HIT_FORWARD: mainSetExplorer(ExplorerCore::goForward(v), ""); return;
            case ExplorerCore::HIT_UP: explorerUp(v); return;
            case ExplorerCore::HIT_SCROLL: {
                const ExplorerCore::View w = ExplorerCore::scroll(v, h.value, Photos::total());
                if (w.top != v.top) mainSetExplorer(w, "");
                return;
            }
            case ExplorerCore::HIT_BACK_DROP:   // P-2026-11-29.37: ▾ Quay lại / Xem ▾ — their menus
            case ExplorerCore::HIT_VIEW_DROP:
                applyClick(InputCore::dropOpen(XPCore::PROG_EXPLORER, h.kind == ExplorerCore::HIT_BACK_DROP
                                                                          ? Drop::M_EX_BACK : Drop::M_EX_VIEWS));
                return;
            case ExplorerCore::HIT_ITEM:
                v.sel = h.value;
                if (a.dbl && h.value >= 0 && v.place == ExplorerCore::PLACE_PHOTOS) { mainSetExplorer(v, ""); explorerOpenPhoto(v); return; }
                if (a.dbl && h.value >= 0 && (ExplorerCore::rowItems(v.place) || v.place == ExplorerCore::PLACE_VIDEOS)) {
                    explorerOpenRow(v);   // P-.44 / .46
                    return;
                }
                mainSetExplorer(v, "");
                return;
            case ExplorerCore::HIT_RESTORE: v.sel = -1; mainSetExplorer(v, "restore"); return;
            case ExplorerCore::HIT_EMPTY: v.confirm = ExplorerCore::CONFIRM_EMPTY; mainSetExplorer(v, ""); return;
            case ExplorerCore::HIT_YES: {
                const char* what = ExplorerCore::confirmWhat(v.confirm);
                v.confirm = ExplorerCore::CONFIRM_NONE;
                v.sel = -1;
                mainSetExplorer(v, what);
                return;
            }
            case ExplorerCore::HIT_NO: v.confirm = ExplorerCore::CONFIRM_NONE; mainSetExplorer(v, ""); return;
            default: return;
        }
    }
    if (a.prog == XPCore::PROG_CLOCK) {
        time_t now = time(nullptr);
        struct tm t; localtime_r(&now, &t);
        const int y = t.tm_year + 1900, m = t.tm_mon + 1;
        const ClockCore::Hit h = ClockCore::hitAt(g_clockView, a.x, a.y, y, m);
        if (h.kind == ClockCore::HIT_NONE) return;
        bool sync = false;
        int zone = -1;
        const ClockCore::View v = ClockCore::apply(g_clockView, h, y, m, ClockCore::zoneIndex(g_settings.tzMinutes),
                                                   sync, zone);
        if (zone >= 0 && zone < ClockCore::kZoneCount) {      // the device's time zone (as Cài đặt, saved)
            g_settings.tzMinutes = ClockCore::kZoneMin[zone];
            Storage::save(g_settings);
            mainSettingsChanged();
        }
        mainSetClock(v, sync);
    }
}   // Alt+Tab: "Alt let go" (the app's key is one press, R-DK-25)

static InputCore::ClickTrack g_clicks;

static void showMenu(XPCore::MenuKind k, bool all = false) {
    Control::Menu m;
    m.kind = k;
    m.all = all;
    mainSetMenu(m);
}

// Apply what a left click does (the same device functions the app's HTTP commands use).
static void applyClick(const InputCore::Action& a) {
    using namespace InputCore;
    switch (a.kind) {
        case ACT_SELECT:
            if (a.prog != g_windows.sel) {
                g_windows.sel = a.prog;
                drawActive();
                Cursor::overlay();
            }
            break;
        case ACT_OPEN:
            if (a.prog == XPCore::PROG_MINES) minesShow();         // the device's game (stage 4)
            if (a.prog == XPCore::PROG_EXPLORER && a.arg >= 0) explorerAt((uint8_t)a.arg);
            if (a.prog == XPCore::PROG_HELP) { helpOpen(Help::P_CONTENTS); break; }   // P-2026-11-29.42: Start › Trợ giúp
            mainShowChannel(XPCore::progName(a.prog));
            break;
        case ACT_TASKBAR:
            if (a.prog == XPCore::progOf(mainActiveChannelName())) {       // on screen: down (XP)
                Control::minimizeWindow(g_windows, a.prog);
                mainNoteMinimize();
                mainShowChannel("Home");
            } else {
                mainShowChannel(XPCore::progName(a.prog));
            }
            break;
        case ACT_MINIMIZE:
            if (a.prog != XPCore::progOf(mainActiveChannelName())) {    // from a menu: a window not on screen
                Control::minimizeWindow(g_windows, a.prog);
                showMenu(XPCore::MENU_NONE);
                break;
            }
            Control::minimizeWindow(g_windows, a.prog);
            mainNoteMinimize();
            mainShowChannel("Home");
            break;
        case ACT_CLOSE:
            if (a.prog != XPCore::progOf(mainActiveChannelName())) {
                Control::removeWindow(g_windows, a.prog);
                showMenu(XPCore::MENU_NONE);
                break;
            }
            Control::closeWindow(g_windows, a.prog);
            mainShowChannel(g_windows.top >= 0 ? XPCore::progName(g_windows.top) : "Home");
            break;
        case ACT_DROP_OPEN: {   // P-2026-11-29.37: a menu-bar drop-down (or ▾) opens
            Control::Menu m;
            m.kind = XPCore::MENU_DROP;
            m.drop = a.arg;
            m.prog = a.prog;
            m.hover = (int8_t)a.x;
            mainSetMenu(m);
            break;
        }
        case ACT_DROP_HOVER: {
            Control::Menu m = g_menu;
            m.hover = a.arg;
            m.folder = (int8_t)a.x;
            m.fitem = (int8_t)a.y;
            mainSetMenu(m);
            break;
        }
        case ACT_DROP: {        // an item chosen: the menu goes, the window does it
            const Control::Menu was = g_menu;
            if (was.kind != XPCore::MENU_DROP) {   // P-.40: a context menu's sub-menu — the menu goes as it always did
                dropDo(a.prog, (uint8_t)a.arg, a.x);
                showMenu(XPCore::MENU_NONE);
                break;
            }
            g_menu = Control::Menu();
            if (!dropDo(a.prog, (uint8_t)a.arg, a.x)) {
                int16_t r[3][4];
                XPMenu::dropRects(was, r);
                for (int i = 0; i < 3; i++) if (r[i][2]) repaintRect(r[i][0], r[i][1], r[i][2], r[i][3]);
                if (Taskbar::shown()) Taskbar::update(barState(millis()), g_settings.clock24h);
                Cursor::overlay();
            }
            break;
        }
        case ACT_PROPS:         // P-2026-11-29.39: Thuộc tính of a desktop icon / Thùng rác / the taskbar
            if (a.arg == Props::K_PROGRAM) propsOpen(Props::program(a.prog));
            else if (a.arg == Props::K_BIN) propsOpen(Props::bin());
            else propsOpen(Props::taskbar(g_settings.trayClock));
            break;
        case ACT_RUN_BOX:       // P-2026-11-29.45: Start › Chạy...
            runOpen();
            break;
        case ACT_RUN:
            if (g_run) {
                const int lw = RunCore::listH(*g_run);
                const bool ew = RunCore::empty(*g_run);
                runAfter(RunCore::click(*g_run, a.x, a.y), lw, ew);
            }
            break;
        case ACT_RUN_KEY:
            if (g_run) {
                const int lw = RunCore::listH(*g_run);
                const bool ew = RunCore::empty(*g_run);
                runAfter(RunCore::key(*g_run, (uint8_t)a.arg, (a.x & InputCore::MOD_ALT) != 0), lw, ew);
            }
            break;
        case ACT_ABOUT_CLOSE:   // P-2026-11-29.38: only the box's area repaints (the window under it, its menu bar)
            g_about.prog = -1;
            repaintRect(8, 26, 224, 184);
            Cursor::overlay();
            break;
        case ACT_SOL_NEW:       // P-2026-11-29.36: Xếp bài › Trò chơi › Ván mới
            g_menu = Control::Menu();
            solDeal();
            drawActive();
            Cursor::overlay();
            break;
        case ACT_NOTE_OPEN:     // P-2026-11-29.35: Ghi chú › Tệp › Mở... — the box, the note shown picked
            g_menu = Control::Menu();
            g_note.open = true;
            g_note.sel = 0;
            drawActive();
            Cursor::overlay();
            break;
        case ACT_EMPTY_TRASH:   // P-2026-11-29.34: desktop Thùng rác › Dọn sạch — XP asks first
            explorerAt(ExplorerCore::PLACE_TRASH);
            g_explorerView.confirm = ExplorerCore::CONFIRM_EMPTY;
            g_menu = Control::Menu();
            mainShowChannel("Explorer");
            break;
        case ACT_MENU_OPEN: {
            // P-2026-11-29.34: a right click on a desktop icon selects it first (XP).
            if ((a.arg == XPCore::MENU_ICON_PROG || a.arg == XPCore::MENU_ICON_TRASH) && g_windows.sel != a.prog) {
                g_windows.sel = a.prog;
                drawActive();
            }
            Control::Menu m;
            m.kind = (XPCore::MenuKind)a.arg;
            m.x = a.x;
            m.y = a.y;
            m.minimized = a.min;
            m.prog = a.prog;
            mainSetMenu(m);
            break;
        }
        case ACT_HOVER: {
            Control::Menu m = g_menu;
            m.hover = a.arg;
            m.sub = -1;
            mainSetMenu(m);
            break;
        }
        case ACT_ALTTAB: {
            if (!g_windows.n) break;
            int8_t list[XPCore::PROG_COUNT];
            const int n = XPAltTab::order(list);
            Control::Menu m;
            m.kind = XPCore::MENU_ALTTAB;
            m.hover = g_menu.kind == XPCore::MENU_ALTTAB ? (int8_t)((g_menu.hover + a.arg + n) % n)
                                                        : (int8_t)XPCore::altTabSel(a.arg < 0 ? n - 1 : -1, n);
            mainSetMenu(m);
            g_altCommitAt = millis() + 1000;
            break;
        }
        case ACT_ALTTAB_CANCEL:
            showMenu(XPCore::MENU_NONE);
            break;
        case ACT_INSIDE:
            insideClick(a);
            break;
        case ACT_INSIDE_KEY:
            insideKey(a);
            break;
        case ACT_FILE: {   // P-2026-11-29.33: Explorer's file menu (the menu goes first, as XP)
            showMenu(XPCore::MENU_NONE);
            ExplorerCore::View v = g_explorerView;
            if (v.sel < 0) break;
            if (a.arg == FILE_OPEN) {
                explorerOpenPhoto(v);
            } else if (a.arg == FILE_WALLPAPER) {   // P-2026-11-29.39
                if (v.place == ExplorerCore::PLACE_PHOTOS) setWallpaperPhoto(v.sel);
            } else if (a.arg == FILE_PROPS) {
                propsOpen(v.place == ExplorerCore::PLACE_TRASH ? Props::trashed(v.sel) : Props::photo(v.sel));
            } else if (a.arg == FILE_RESTORE) {
                v.sel = -1;
                mainSetExplorer(v, "restore");
            } else {
                v.confirm = v.place == ExplorerCore::PLACE_TRASH ? ExplorerCore::CONFIRM_PURGE
                                                                 : ExplorerCore::CONFIRM_DELETE;
                mainSetExplorer(v, "");
            }
            break;
        }
        case ACT_START:
            showMenu(g_menu.kind == XPCore::MENU_START ? XPCore::MENU_NONE : XPCore::MENU_START);
            break;
        case ACT_START_ALL:
            showMenu(XPCore::MENU_START, !g_menu.all);
            break;
        case ACT_START_NAV: {   // P-2026-11-29: keys in Start › All Programs / its folders
            Control::Menu m = g_menu;
            m.all = a.min;
            m.hover = a.prog;
            m.sub = a.min ? a.arg : -1;
            m.folder = a.min ? (int8_t)a.x : -1;
            m.fitem = a.min ? (int8_t)a.y : -1;
            g_folderWant = -2;
            g_folderKeys = true;
            mainSetMenu(m);
            break;
        }
        case ACT_FOLDER:
            if (g_menu.folder != a.arg) {
                Control::Menu m = g_menu;
                m.folder = a.arg;
                m.fitem = -1;
                g_folderWant = -2;
                mainSetMenu(m);
            }
            break;
        case ACT_SHOW_DESKTOP:
            Control::showDesktop(g_windows);
            g_menu = Control::Menu();
            mainShowChannel("Home");
            break;
        case ACT_TURNOFF_BOX:
            showMenu(XPCore::MENU_TURNOFF);
            break;
        case ACT_SLIDE:         // P-2026-11-29.36: the slide show's bar / keys
            switch (a.arg) {
                case PhotoView::S_PREV: chPhotoStep(-1); drawActive(); markSlide(millis()); break;
                case PhotoView::S_NEXT: chPhotoStep(1); drawActive(); markSlide(millis()); break;
                case PhotoView::S_PAUSE:
                    chPhotoPaused(!chPhotoIsPaused());
                    markSlide(millis());
                    repaintRect(122, 4, 114, 26);
                    break;
                case PhotoView::S_DEL:
                    if (!chPhotoRemote()) { slideEnd(); chPhotoConfirm(true); drawActive(); }
                    break;
                default: slideEnd(); break;
            }
            Cursor::overlay();
            break;
        case ACT_LOGOFF_BOX:    // P-2026-11-29.36: Start › Đăng xuất
            showMenu(XPCore::MENU_LOGOFF);
            break;
        case ACT_LOGOFF:        // every window closes, XP's welcome screen
            g_windows = Control::Windows();
            g_menu = Control::Menu();
            g_loggedOff = true;
            refreshScreen(true);
            Cursor::overlay();
            break;
        case ACT_LOGON:
            g_loggedOff = false;
            g_menu = Control::Menu();
            mainShowChannel("Home");
            Cursor::overlay();
            break;
        case ACT_STANDBY:
            mainSetScreenOn(false);
            break;
        case ACT_POWER_OFF:
            showMenu(XPCore::MENU_NONE);
            mainSetPower(false);
            break;
        case ACT_RESTART:
            showMenu(XPCore::MENU_NONE);
            mainRestart();
            break;
        case ACT_START_CLOSE:
        case ACT_TURNOFF_CLOSE:
        case ACT_MENU_CLOSE:
            showMenu(XPCore::MENU_NONE);
            break;
        case ACT_NONE:
            break;
    }
}

// Stage 5: a key inside Trình quản lý tác vụ / Thuộc tính màn hình / Máy tính bỏ túi / Explorer, as XP.
static void insideKey(const InputCore::Action& a) {
    using namespace InputCore;
    if (cplKey(a) || solNoteKey(a) || photoKey(a)) return;
    const int k = a.arg;
    if (a.prog == XPCore::PROG_DISPLAY) {
        if (k == KEY_ESC) closeShown(XPCore::PROG_DISPLAY);
        else if (k == KEY_ENTER) { displaySave(); closeShown(XPCore::PROG_DISPLAY); }
        return;
    }
    if (a.prog == XPCore::PROG_CALC) {
        if (k == KEY_ENTER) calcPress(23);
        else if (k == KEY_ESC) calcPress(CalcCore::KEY_C);
        else if (k == KEY_BACKSPACE) calcPress(CalcCore::KEY_BACK);
        else if (k == KEY_DELETE) calcPress(CalcCore::KEY_CE);
        return;
    }
    if (a.prog == XPCore::PROG_TASKMGR) {
        int8_t rows[6];
        const int n = taskRows(rows);
        Perf::View v = g_taskMgrView;
        if (v.tab != 0 || !n) return;
        if (k == KEY_DOWN || k == KEY_UP) {
            v.sel = (int8_t)(v.sel < 0 ? 0 : v.sel + (k == KEY_DOWN ? 1 : -1));
            if (v.sel < 0) v.sel = 0;
            if (v.sel >= n) v.sel = (int8_t)(n - 1);
            mainSetTaskMgr(v);
            drawActive();
        } else if (k == KEY_ENTER && v.sel >= 0 && v.sel < n) {   // = Chuyển tới
            taskToFront(rows[v.sel]);
        } else if (k == KEY_DELETE && v.sel >= 0 && v.sel < n) {   // XP: Delete = Kết thúc tác vụ
            const int p = rows[v.sel];
            v.sel = -1;
            mainSetTaskMgr(v);
            Control::removeWindow(g_windows, p);
            drawActive();
        }
        return;
    }
    if (a.prog == XPCore::PROG_HELP) {    // P-2026-11-29.42: ↑ ↓ scroll 13 px, Backspace / Alt+← Quay lại, Alt+→ Tiến
        Help::View v = g_help;
        if ((a.x & MOD_ALT) && k == KEY_LEFT) v = Help::goBack(v);
        else if ((a.x & MOD_ALT) && k == KEY_RIGHT) v = Help::goForward(v);
        else if (k == KEY_BACKSPACE) v = Help::goBack(v);
        else if (k == KEY_UP || k == KEY_DOWN) v = Help::scrollBy(v, k == KEY_UP ? -Help::kStep : Help::kStep, chHelpHeight());
        else return;
        if (v.page != g_help.page || v.scroll != g_help.scroll) helpChanged(v);
        return;
    }
    if (a.prog == XPCore::PROG_SEARCH) {    // P-2026-11-29.45: the field / the list (Tab between them, as XP)
        if (g_search) searchDo(SearchCore::key(*g_search, (uint8_t)k));
        return;
    }
    if (a.prog == XPCore::PROG_MEDIA) {     // P-2026-11-29.46: Space (typed) / ← → / ↑ ↓ / Enter / Alt+Enter / Esc
        if (g_media) mediaDo(MediaCore::key(*g_media, (uint8_t)k, (a.x & MOD_ALT) != 0));
        return;
    }
    if (a.prog == XPCore::PROG_NETSTAT) {   // P-2026-11-29.44: Enter / Esc = Đóng (XP's default button), ← → the tabs
        if (k == KEY_ENTER || k == KEY_ESC) closeShown(XPCore::PROG_NETSTAT);
        else if (k == KEY_LEFT || k == KEY_RIGHT) netStatTab(k == KEY_LEFT ? NetStat::TAB_GENERAL : NetStat::TAB_SUPPORT);
        return;
    }
    if (a.prog == XPCore::PROG_PROPS) {   // P-2026-11-29.39: Enter = OK, Esc = Hủy (XP)
        if (k == KEY_ENTER) { propsApply(); closeShown(XPCore::PROG_PROPS); }
        else if (k == KEY_ESC) closeShown(XPCore::PROG_PROPS);
        return;
    }
    if (a.prog == XPCore::PROG_EXPLORER) {
        ExplorerCore::View v = g_explorerView;
        if (v.confirm != ExplorerCore::CONFIRM_NONE) {          // the box: Enter = Có (preselected), Esc = Không
            if (k == KEY_ENTER) {
                const char* what = ExplorerCore::confirmWhat(v.confirm);
                v.confirm = ExplorerCore::CONFIRM_NONE; v.sel = -1;
                mainSetExplorer(v, what);
            } else if (k == KEY_ESC) {
                v.confirm = ExplorerCore::CONFIRM_NONE; mainSetExplorer(v, "");
            }
            return;
        }
        if (k == KEY_BACKSPACE && v.place != ExplorerCore::PLACE_COMPUTER) {   // XP: up one level
            explorerUp(v);
            return;
        }
        if ((a.x & MOD_ALT) && (k == KEY_LEFT || k == KEY_RIGHT)) {   // XP: Alt+← Quay lại, Alt+→ Tiến
            const ExplorerCore::View w = k == KEY_LEFT ? ExplorerCore::goBack(v) : ExplorerCore::goForward(v);
            if (w.place != v.place) mainSetExplorer(w, "");
            return;
        }
        if (v.place == ExplorerCore::PLACE_TRASH && k == KEY_DELETE && v.sel >= 0) {   // XP: delete it for good?
            v.confirm = ExplorerCore::CONFIRM_PURGE; mainSetExplorer(v, "");
            return;
        }
        if (v.place == ExplorerCore::PLACE_VIDEOS) {   // P-2026-11-29.46: ↑ ↓ the videos, Enter plays
            const int n = g_media ? g_media->n : 0;
            if ((k == KEY_UP || k == KEY_DOWN) && n) {
                int sel = v.sel < 0 ? 0 : v.sel + (k == KEY_UP ? -1 : 1);
                sel = sel < 0 ? 0 : sel >= n ? n - 1 : sel;
                ExplorerCore::View w = v;
                w.sel = (int8_t)sel;
                if (sel < w.top) w.top = (uint8_t)sel;
                if (sel >= w.top + ExplorerCore::kVidRows) w.top = (uint8_t)(sel - ExplorerCore::kVidRows + 1);
                if (w.sel != v.sel) mainSetExplorer(w, "");
            } else if (k == KEY_ENTER && v.sel >= 0) explorerOpenRow(v);
            return;
        }
        if (ExplorerCore::rowItems(v.place)) {   // P-2026-11-29.44: Tài liệu của tôi / Kết nối mạng — ↑ ↓, Enter
            if (k == KEY_UP || k == KEY_DOWN) {
                const ExplorerCore::View w = ExplorerCore::moveRow(v, k == KEY_UP ? -1 : 1);
                if (w.sel != v.sel) mainSetExplorer(w, "");
            } else if (k == KEY_ENTER && v.sel >= 0) explorerOpenRow(v);
            return;
        }
        if (v.place != ExplorerCore::PLACE_PHOTOS) return;
        const int dx = k == KEY_LEFT ? -1 : k == KEY_RIGHT ? 1 : 0, dy = k == KEY_UP ? -1 : k == KEY_DOWN ? 1 : 0;
        if (dx || dy) { mainSetExplorer(ExplorerCore::move(v, dx, dy, Photos::total()), ""); return; }
        if (k == KEY_ENTER && v.sel >= 0) { explorerOpenPhoto(v); return; }
        if (k == KEY_DELETE && v.sel >= 0) { v.confirm = ExplorerCore::CONFIRM_DELETE; mainSetExplorer(v, ""); }
    }
}

// Alt+Tab box up and Alt let go (1 s without another Alt+Tab): the window chosen comes up (XP).
static void altTabCommit() {
    if (g_menu.kind != XPCore::MENU_ALTTAB) return;
    int8_t list[XPCore::PROG_COUNT];
    const int n = XPAltTab::order(list);
    const int sel = XPCore::altTabSel(g_menu.hover, n);
    showMenu(XPCore::MENU_NONE);
    if (sel >= 0 && list[sel] != XPCore::progOf(mainActiveChannelName())) mainShowChannel(XPCore::progName(list[sel]));
}

// The presses (v2 mouse: left = a click, double click as XP; right = context menus) and keys that came in.
static void inputTick() {
    Cursor::PressAt pr[4];
    const int n = Cursor::takePresses(pr, 4);
    InputCore::KeyPress ks[4];
    const int nk = Cursor::takeKeys(ks, 4);
    const bool ready = g_activeCount && g_power.p == Control::POWER_ON && cursorAllowed();
    // R-DK-34: typed text — its bytes leave the queue with their key (in order, below); not ready → dropped.
    if (!ready) for (int i = 0; i < nk; i++) if (ks[i].key == InputCore::KEY_TEXT) Cursor::takeText(nullptr, ks[i].mods);
    if (g_menu.kind == XPCore::MENU_ALTTAB && (int32_t)(millis() - g_altCommitAt) >= 0) altTabCommit();
    if (g_calcUpAt && (int32_t)(millis() - g_calcUpAt) >= 0) {   // Máy tính bỏ túi: the pressed key lets go
        g_calcUpAt = 0;
        mainSetCalc(CalcCore::viewOf(g_calc, CalcCore::KEY_NONE));
    }
    if (!ready) return;
    for (int i = 0; i < n; i++) {
        const int x = pr[i].x, y = pr[i].y;
        if (pr[i].press == InputCore::PRESS_RIGHT) {
            applyClick(InputCore::rightClick(inputScene(), x, y, g_windows.minMask));
            continue;
        }
        const bool dbl = InputCore::doubleClick(g_clicks, pr[i].at, x, y);
        applyClick(InputCore::leftClick(inputScene(), x, y, dbl));
    }
    for (int i = 0; i < nk; i++) {
        if (ks[i].key == InputCore::KEY_TEXT) {   // R-DK-34 / P-2026-11-29.45: into the box with the caret
            char t[InputCore::kTextMax + 1];
            const int n = Cursor::takeText(t, ks[i].mods);
            typeText(t, n);
            continue;
        }
        // Alt+Tab, or Shift+Tab while the box is up (= Alt+Shift+Tab: one tile back, the box stays).
        const bool altTab = ks[i].key == InputCore::KEY_TAB
                            && ((ks[i].mods & InputCore::MOD_ALT)
                                || ((ks[i].mods & InputCore::MOD_SHIFT) && g_menu.kind == XPCore::MENU_ALTTAB));
        // Another key while the box is up: Alt was let go first (Esc cancels instead).
        if (g_menu.kind == XPCore::MENU_ALTTAB && !altTab && ks[i].key != InputCore::KEY_ESC) altTabCommit();
        applyClick(InputCore::keyAction(inputScene(), ks[i].key, ks[i].mods, g_menu.kind == XPCore::MENU_ALTTAB));
    }
}

// P-2026-11-27.24 (XP-Pointer): what the mouse cursor is over — a Start menu / sub-menu row or a Tắt
// máy tính button lights (when the app picked none), a taskbar / caption button turns hot.
static void pointerTick() {
    // P-2026-11-29.36: the slide show's bar (and the pointer) while the mouse moves, gone 3 s after it rests.
    if (g_slideOn) {
        static uint8_t lastX = 255, lastY = 255;
        const uint32_t now = millis();
        if (Cursor::seen() && (Cursor::x() != lastX || Cursor::y() != lastY)) {
            const bool first = lastX == 255;
            lastX = Cursor::x();
            lastY = Cursor::y();
            if (!first) {
                g_slideBarUntil = now + PhotoView::kBarMs;
                if (!g_slideBar) { g_slideBar = true; chSlideBar(true); repaintRect(122, 4, 114, 26); }
            }
        } else if (g_slideBar && (int32_t)(now - g_slideBarUntil) >= 0) {
            g_slideBar = false;
            chSlideBar(false);
            repaintRect(122, 4, 114, 26);
        }
    }
    const bool mouse = Cursor::mouseMode() && g_activeCount && g_power.p == Control::POWER_ON;
    const int x = Cursor::x(), y = Cursor::y();
    // Menu rows.
    int8_t hv = -1, sb = -1, fi = -1, want = -2;
    if (mouse && g_menu.kind == XPCore::MENU_START) {
        PointerCore::StartLayout L;
        PointerCore::startLayout(mainStartInputs(), L);
        hv = (int8_t)PointerCore::startHit(L, g_menu.all, x, y, g_menu.folder);
        sb = (int8_t)PointerCore::subHit(L, g_menu.all, x, y);
        fi = (int8_t)PointerCore::folderHit(L, g_menu.all, g_menu.folder, x, y);
        if (sb >= 0) want = (int8_t)PointerCore::folderOfSub(L.sub[sb]);   // a program row closes the folder
    } else if (mouse && g_menu.kind == XPCore::MENU_LOGOFF) {
        hv = (int8_t)PointerCore::logOffHit(x, y);
    } else if (mouse && g_menu.kind == XPCore::MENU_TURNOFF) {
        hv = (int8_t)PointerCore::turnOffHit(x, y);
    }
    if (hv != g_autoHover || sb != g_autoSub || fi != g_autoFItem) {
        const Control::Menu was = litMenu();
        g_autoHover = hv;
        g_autoSub = sb;
        g_autoFItem = fi;
        g_folderKeys = false;
        // Stage 3: the pointer moved onto another row — it takes over from the arrow keys' pick.
        if (Cursor::deviceDriven()) g_menu.hover = g_menu.sub = g_menu.fitem = -1;
        if (g_menu.kind == XPCore::MENU_START || g_menu.kind == XPCore::MENU_TURNOFF
            || g_menu.kind == XPCore::MENU_LOGOFF) {
            relightMenu(was);
            Cursor::overlay();
        }
    }
    // P-2026-11-29.33: resting 400 ms on an All Programs row opens its folder / closes the open one (XP).
    if (want == -2 || want == g_menu.folder || g_folderKeys) {
        g_folderWant = -2;
    } else if (want != g_folderWant) {
        g_folderWant = want;
        g_folderAt = millis() + 400;
    } else if ((int32_t)(millis() - g_folderAt) >= 0) {
        Control::Menu m = g_menu;
        m.folder = want;
        m.fitem = -1;
        g_folderWant = -2;
        mainSetMenu(m);
    }
    // Stage 3: a context menu the device opened lights the item under the pointer (dim ones too, as XP); only when
    // the pointer moves onto another item, so an arrow key's pick stays while it rests.
    static int8_t ptrItem = -2, ptrSub = -2;
    static uint32_t subAt = 0;   // P-2026-11-29.40: ▸ opens its sub-menu after the pointer rests 400 ms (XP)
    if (mouse && Cursor::deviceDriven() && XPCore::contextMenu(g_menu.kind)) {
        int mx = g_menu.x, my = g_menu.y;
        XPCore::menuClamp(g_menu.kind, mx, my);
        const bool hasSub = g_menu.kind == XPCore::MENU_DESKTOP || g_menu.kind == XPCore::MENU_TASKBAR;
        int8_t si = -2;
        if (g_menu.folder >= 0) {   // over the open sub-menu: its item lit
            const Drop::Built p = Drop::ctxParent(mx, my, XPCore::menuW(g_menu.kind));
            const Drop::Built sb = Drop::build(g_menu.folder, mainDropCtx(), &p);
            if (Drop::has(sb, x, y)) si = (int8_t)Drop::itemAt(sb, x, y);
        }
        bool inside = false;
        const int8_t it = si != -2 ? g_menu.hover : (int8_t)InputCore::menuItemAt(g_menu.kind, mx, my, x, y, inside);
        if (si != -2) {
            if (si != ptrSub) {
                ptrSub = si;
                if (si != g_menu.fitem) applyClick(InputCore::dropHover(XPCore::PROG_NONE, g_menu.hover, g_menu.folder, si));
            }
        } else if (it != ptrItem || ptrSub != -2) {
            ptrItem = it;
            ptrSub = -2;
            if (it != g_menu.hover || (g_menu.folder >= 0 && it != 0 && it >= 0)) {
                Control::Menu m = g_menu;
                m.hover = it;
                if (it >= 0 && it != 0) { m.folder = -1; m.fitem = -1; }   // another item: the sub-menu goes
                mainSetMenu(m);
            }
            subAt = hasSub && it == 0 && g_menu.folder < 0 ? millis() + 400 : 0;
        }
        if (subAt && (int32_t)(millis() - subAt) >= 0) {
            subAt = 0;
            if (g_menu.hover == 0 && g_menu.folder < 0)
                applyClick(InputCore::dropHover(XPCore::PROG_NONE, 0, g_menu.kind == XPCore::MENU_DESKTOP
                                                                      ? Drop::M_DESK_ARRANGE : Drop::M_BAR_TOOLBARS, -1));
        }
    } else {
        ptrItem = ptrSub = -2;
        subAt = 0;
    }
    // P-2026-11-29.37: over a drop-down (XP): its item lit (dim ones too), ▸ opens its sub-menu, the sub-menu's item
    // lit; another item of the same menu bar opens that menu. Only when the pointer moves onto something else.
    static int16_t ptrDrop = -1;
    if (mouse && Cursor::deviceDriven() && g_menu.kind == XPCore::MENU_DROP) {
        const Drop::Ctx c = mainDropCtx();
        const Drop::Built b = Drop::build(g_menu.drop, c);
        Drop::Built sb{};
        if (g_menu.folder >= 0) sb = Drop::build(g_menu.folder, c, &b);
        const int prog = Drop::progOf(g_menu.drop);
        const int bm = Drop::barIndex(g_menu.drop) >= 0 ? Drop::barMenuAt(prog, x, y) : Drop::M_NONE;
        const int si = sb.n && Drop::has(sb, x, y) ? Drop::itemAt(sb, x, y) : -2;
        const int it = si == -2 && Drop::has(b, x, y) ? Drop::itemAt(b, x, y) : -2;
        const int16_t key = (int16_t)((bm + 2) * 1000 + (si + 2) * 30 + (it + 2));
        if (key != ptrDrop) {
            ptrDrop = key;
            if (bm != Drop::M_NONE && bm != g_menu.drop) {
                applyClick(InputCore::dropOpen(prog, bm));
            } else if (si != -2) {
                if (si != g_menu.fitem) applyClick(InputCore::dropHover(prog, g_menu.hover, g_menu.folder, si));
            } else if (it != -2) {
                const int sub = it >= 0 ? Drop::subOf(b, it) : Drop::M_NONE;
                if (it != g_menu.hover || sub != g_menu.folder)
                    applyClick(InputCore::dropHover(prog, it, sub, sub == g_menu.folder ? g_menu.fitem : -1));
            }
        }
    } else {
        ptrDrop = -1;
    }
    // Hot buttons: only with no menu over the screen, on a screen with the taskbar.
    int8_t hot = PointerCore::kHotNone;
    if (mouse && g_menu.kind == XPCore::MENU_NONE && Taskbar::shown()) {
        const char* name = kChannels[g_activeIdx[g_activePtr]].name;
        const bool caption = g_contentDue || XPCore::framesFirst(name);
        hot = PointerCore::hotAt(Taskbar::state(), caption, x, y);
    }
    // P-2026-11-28.28–.31: a window's own buttons under the mouse (hot ring); it repaints only those.
    if (g_menu.kind == XPCore::MENU_NONE && !g_contentDue && g_activeCount && !aboutShown() && !runShown()) {   // P-.38 / .45: not under a box
        const char* name = kChannels[g_activeIdx[g_activePtr]].name;
        const int px = mouse ? x : -1, py = mouse ? y : -1;
        if (!strcmp(name, "TaskMgr") && chTaskMgrPointer(px, py)) Cursor::overlay();
        if (!strcmp(name, "Display") && chDisplayPointer(px, py)) Cursor::overlay();
        if (!strcmp(name, "Calc") && chCalcPointer(px, py)) Cursor::overlay();
        if (!strcmp(name, "Props") && chPropsPointer(px, py)) Cursor::overlay();   // P-2026-11-29.39
        if (!strcmp(name, "Help") && chHelpPointer(px, py)) Cursor::overlay();     // P-2026-11-29.42
        if (!strcmp(name, "NetStatus") && chNetStatPointer(px, py)) Cursor::overlay();   // P-2026-11-29.44
        if (!strcmp(name, "Search") && chSearchPointer(px, py)) Cursor::overlay();       // P-2026-11-29.45
        if (!strcmp(name, "Media") && chMediaPointer(px, py)) Cursor::overlay();         // P-2026-11-29.46
        if (!strcmp(name, "Explorer") && chExplorerPointer(px, py)) Cursor::overlay();
        if (!strcmp(name, "Photo") && chPhotoPointer(px, py)) Cursor::overlay();
        if (!strcmp(name, "Slideshow") && chSlidePointer(px, py)) Cursor::overlay();
        const int cp = XPCore::progOf(name);
        if ((cp == XPCore::PROG_ADDREMOVE || cp == XPCore::PROG_REGION || cp == XPCore::PROG_AGENTCARDS)
            && chCplPointer(cp, px, py)) Cursor::overlay();
        if (cp == XPCore::PROG_SOL && chSolPointer(px, py)) Cursor::overlay();
        if (cp == XPCore::PROG_FREECELL && chFreeCellPointer(px, py)) Cursor::overlay();   // P-2026-11-29.41
    }
    if (hot != XP::hot()) {
        const PointerCore::Rect was = PointerCore::hotRect(XP::hot()), now = PointerCore::hotRect(hot);
        XP::setHot(hot);
        if (was.w) repaintRect(was.x, was.y, was.w, was.h);
        if (now.w) repaintRect(now.x, now.y, now.w, now.h);
        Cursor::overlay();
    }
}

// The Clock window touched from the app (POST /api/clock, P-2026-11-26.22):
// tab, viewed month / year, chosen day, open list. Repaints the window when it
// is on screen. [sync] asks the time servers again now ("Cập nhật ngay").
void mainSetClock(const ClockCore::View& v, bool sync) {
    g_clockView = v;
    if (sync) {
        configTime(0, 0, "pool.ntp.org", "time.google.com");
        Storage::applyTimezone(g_settings);
    }
    if (g_activeCount && !strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Clock") && g_menu.kind == XPCore::MENU_NONE)
        drawActive();
}

// The Task Manager touched from the app (POST /api/taskmgr, P-2026-11-28.28): tab / selected row.
// On screen a new tab repaints the window, a new row only the list (tick()).
void mainSetTaskMgr(const Perf::View& v) {
    const bool tabChanged = v.tab != g_taskMgrView.tab;
    g_taskMgrView = v;
    if (tabChanged && g_activeCount && !strcmp(kChannels[g_activeIdx[g_activePtr]].name, "TaskMgr")
        && g_menu.kind == XPCore::MENU_NONE && !g_contentDue) {
        drawActive();
    }
}

// Display Properties touched from the app (POST /api/display, P-2026-11-28.30): on screen only what changed
// repaints; a new tab / the drop list opening or closing repaints the window.
void mainSetDisplay(const DisplayCore::View& v) {
    g_displayView = v;
    if (!g_activeCount || strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Display")
        || g_menu.kind != XPCore::MENU_NONE || g_contentDue) return;
    if (!chDisplaySet(v, &g_settings)) drawActive();
    else Cursor::overlay();
}

// Máy tính bỏ túi from the app (POST /api/calc, P-2026-11-28.31): on screen only the display / memory cell /
// the keys that changed repaint.
void mainSetCalc(const CalcCore::View& v) {
    g_calcView = v;
    if (g_activeCount && !strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Calc")
        && g_menu.kind == XPCore::MENU_NONE && !g_contentDue) {
        chCalcSet(v);
        Cursor::overlay();
    }
}

// Explorer touched from the app (POST /api/explorer, P-2026-11-28.32): the place / selection / scroll / confirm
// box, then what to do ("delete" the selected photo to the bin, "restore" / "empty" the bin, "open" the
// selected photo in the Photo window — the app sends /api/channel Photo after). Returns false when the
// action could not be done (no such item, bin full, file system).
bool mainSetExplorer(const ExplorerCore::View& v, const char* what) {
    bool ok = true;
    bool changed = false;
    if (what && *what) {
        if (!strcmp(what, "delete")) {
            char nm[16];
            Photos::name(g_explorerView.sel, nm, sizeof(nm));
            ok = *nm && Trash::moveIn(nm);
            if (ok) photoGone(nm);
        } else if (!strcmp(what, "restore")) {
            ok = Trash::restore(g_explorerView.sel);
        } else if (!strcmp(what, "empty")) {
            Trash::empty();
        } else if (!strcmp(what, "purge")) {
            ok = Trash::remove(g_explorerView.sel);
        } else if (!strcmp(what, "open")) {
            ok = g_explorerView.sel >= 0 && g_explorerView.sel < Photos::total();
            if (ok) chPhotoShowIndex(g_explorerView.sel);
        }
        changed = ok;
    }
    g_explorerView = v;
    // The window's icon follows the place (the taskbar button reads it before the window draws).
    XPCore::explorerIcon() = chExplorerPlaceIcon(v.place);
    if (g_activeCount && !strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Explorer")
        && g_menu.kind == XPCore::MENU_NONE && !g_contentDue) {
        if (changed || !chExplorerSet(v)) {
            drawActive();
            Taskbar::draw(barState(millis()), g_settings.clock24h);   // the bin's icon may have filled / emptied
            Cursor::overlay();
        } else {
            Cursor::overlay();
        }
    }
    return ok;
}

// A Dò mìn board from the app (POST /api/mines, P-2026-11-27.25): the app keeps the game; on screen
// (no menu over it) only the cells / face / LEDs that changed repaint.
void mainSetMines(const Mines::View& v) {
    const bool onScreen = g_activeCount && !strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Mines")
                       && g_menu.kind == XPCore::MENU_NONE && !g_contentDue;
    chMinesSet(v, onScreen);
    if (onScreen) Cursor::overlay();
}

// A new / deleted wallpaper: repaint the desktop if it is on screen.
void mainWallpaperChanged() {
    if (g_activeCount && !strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Home")) drawActive();
}

// ── Fetch scheduler ──────────────────────────────────────────────────────────

static bool jobEnabled(Job j) {
    switch (j) {
        case JOB_CLAUDE:  return !g_settings.claudeKey.isEmpty();
        case JOB_CODEX:   return !g_settings.codexToken.isEmpty();
        // Reset credits only once the token is known to work.
        case JOB_CODEX_RESETS: return g_codex.cred == Cred::OK || g_codex.cred == Cred::EXPIRING;
        // Weather feeds the Weather, Forecast and Home channels, and the app's weather tab
        // (/api/state "weather") whenever the weather skill is on.
        case JOB_WEATHER: return Weather::configured(g_settings)
                              && (g_settings.showWeather || g_settings.showHome || g_settings.showForecast
                                  || Skill::inList(g_settings.skillsOn.c_str(), "weather"));
        case JOB_STATUS_CLAUDE: return g_settings.showStatus && !g_settings.claudeKey.isEmpty();
        case JOB_STATUS_OPENAI: return g_settings.showStatus && !g_settings.codexToken.isEmpty();
        default: return false;
    }
}

static uint32_t jobIntervalMs(Job j) {
    switch (j) {
        case JOB_WEATHER:       return Weather::intervalMin(g_settings) * 60000UL;
        case JOB_CODEX_RESETS:  return 60UL * 60000UL;
        case JOB_STATUS_CLAUDE:
        case JOB_STATUS_OPENAI: return VendorStatus::kIntervalMin * 60000UL;
        default:                return g_settings.refreshMin * 60000UL;
    }
}

static const FetchPolicy::State& jobPolicy(Job j) {
    switch (j) {
        case JOB_CLAUDE:        return Api::claudePolicy();
        case JOB_CODEX:
        case JOB_CODEX_RESETS:  return Api::codexPolicy();
        case JOB_WEATHER:       return Weather::policy();
        case JOB_STATUS_CLAUDE: return VendorStatus::policy(VendorStatus::CLAUDE);
        default:                return VendorStatus::policy(VendorStatus::OPENAI);
    }
}

void mainTriggerRefresh() {
    uint32_t now = millis();
    for (auto& d : g_jobDue) d = now;
}

uint32_t mainNextFetchInMs() {
    uint32_t now = millis(), best = 0xFFFFFFFF;
    for (int j = 0; j < JOB_COUNT; j++) {
        if (!jobEnabled((Job)j)) continue;
        int32_t in = (int32_t)(g_jobDue[j] - now);
        uint32_t v = in > 0 ? (uint32_t)in : 0;
        if (v < best) best = v;
    }
    return best == 0xFFFFFFFF ? 0 : best;
}

// What a channel's draw() depends on, coarsely: a change means a full redraw
// (loading → data → error / credential-card transitions), otherwise tick()
// picks up new values.
static uint16_t usageShape(bool valid, const char* err, Cred cred) {
    return (valid ? 1 : 0) | (err[0] ? 2 : 0) | ((uint16_t)cred << 2);
}

static void runJob(Job j) {
    uint16_t before = 0, after = 0;
    bool ok = false;
    switch (j) {
        case JOB_CLAUDE:
            before = usageShape(g_claude.valid, g_claude.err, g_claude.cred);
            ok = Api::fetchClaude(g_settings, g_claude);
            Api::refreshCred(g_settings, g_claude, g_codex);
            after = usageShape(g_claude.valid, g_claude.err, g_claude.cred);
            break;
        case JOB_CODEX:
            before = usageShape(g_codex.valid, g_codex.err, g_codex.cred);
            ok = Api::fetchCodex(g_settings, g_codex);
            Api::refreshCred(g_settings, g_claude, g_codex);
            after = usageShape(g_codex.valid, g_codex.err, g_codex.cred);
            break;
        case JOB_CODEX_RESETS:
            ok = Api::fetchCodexResets(g_settings, g_codex);
            break;
        case JOB_WEATHER: {
            const WeatherData& w = Weather::snapshot();
            before = usageShape(w.valid, w.err, Cred::OK);
            ok = Weather::fetch(g_settings);
            after = usageShape(w.valid, w.err, Cred::OK);
            break;
        }
        case JOB_STATUS_CLAUDE: ok = VendorStatus::fetch(VendorStatus::CLAUDE); break;
        case JOB_STATUS_OPENAI: ok = VendorStatus::fetch(VendorStatus::OPENAI); break;
        default: break;
    }
    if (ok && (j == JOB_CLAUDE || j == JOB_CODEX)) UsageHistory::record(g_claude, g_codex);

    uint32_t now = millis();
    const FetchPolicy::State& pol = jobPolicy(j);
    // The resets job is best-effort: it never adopts the usage backoff.
    uint32_t waitMs = (ok || j == JOB_CODEX_RESETS) ? jobIntervalMs(j)
                         : (pol.waitS ? pol.waitS * 1000UL : jobIntervalMs(j));
    g_jobDue[j] = now + waitMs;
    g_lastRefresh = now;
    Serial.printf_P(PSTR("[sched] %s %s → next in %lus (heap=%u maxblk=%u)\n"), kJobName[j],
                  ok ? "ok" : "fail", (unsigned long)(waitMs / 1000),
                  ESP.getFreeHeap(), ESP.getMaxFreeBlockSize());
    refreshScreen(before != after);
}

static void schedulerTick(uint32_t now) {
    if (g_apMode || WiFi.status() != WL_CONNECTED) return;
    if (now - g_lastJobStart < 3000) return;
    for (int i = 0; i < JOB_COUNT; i++) {
        Job j = (Job)i;
        if (!jobEnabled(j) || (int32_t)(now - g_jobDue[j]) < 0) continue;
        // TLS drops the VLW font anyway (Api::tlsGetStream); drop it before
        // measuring. Its metric arrays (7 mallocs, ~2.8 KB with the 231-glyph
        // Vietnamese fonts) sit inside the big free block and made the gate
        // refuse forever (maxblk 18 K < 20 K) though the heap had room.
        if (j != JOB_WEATHER && mainMediaPlaying()) { g_jobDue[j] = now + 10000; return; }   // P-.46: after the video
        if (j != JOB_WEATHER) Display::releaseFont();
        uint32_t blk = ESP.getMaxFreeBlockSize();
        uint32_t freeHeap = ESP.getFreeHeap();
        if (blk < g_minMaxBlk) g_minMaxBlk = blk;
        if (j != JOB_WEATHER && !FetchPolicy::tlsHeapOk(freeHeap, blk)) {
            // Our own memory, not the upstream: defer briefly, never count it
            // as a failure.
            g_jobDue[j] = now + 5000;
            g_heapRefusals++;
            Serial.printf_P(PSTR("[sched] %s deferred: maxblk=%u free=%u\n"), kJobName[j], blk, freeHeap);
            return;
        }
        g_lastJobStart = now;
        // Fetch activity: a 3-px dot in the bottom-right gap, cleared after.
        tft.fillRect(SCREEN_W - 5, 224, 3, 3, Theme::CORAL);
        runJob(j);
        tft.fillRect(SCREEN_W - 5, 224, 3, 3, Theme::BG);
        return;                                      // at most one job per pass
    }
}

// ── WiFi orchestration ───────────────────────────────────────────────────────

static void prepareSta(WiFiMode_t mode) {
    WiFi.persistent(false);
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    delay(150);
    WiFi.mode(mode);
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
    WiFi.setOutputPower(20.5);
    WiFi.setAutoReconnect(true);
    WiFi.hostname(deviceHost());
    delay(100);
}

static bool tryConnect() {
    if (g_settings.wifiSSID.isEmpty()) return false;

    // Two clean attempts of 30 s each, then the setup AP comes up. The AP keeps
    // retrying the saved network in the background (see apStrandRetry), so a
    // router that is simply slow to boot no longer strands the device.
    constexpr int ATTEMPTS    = 2;
    constexpr int ATTEMPT_TICKS = 60;      // 60 × 500 ms = 30 s per attempt

    for (int attempt = 1; attempt <= ATTEMPTS; attempt++) {
        prepareSta(WIFI_STA);
        Serial.printf_P(PSTR("[wifi] attempt %d/%d: connecting to '%s'\n"), attempt, ATTEMPTS, g_settings.wifiSSID.c_str());
        WiFi.begin(g_settings.wifiSSID.c_str(), g_settings.wifiPass.c_str());

        for (int i = 0; i < ATTEMPT_TICKS; i++) {
            if (WiFi.status() == WL_CONNECTED) {
                Serial.printf_P(PSTR("[wifi] connected, IP=%s, RSSI=%d\n"), WiFi.localIP().toString().c_str(), WiFi.RSSI());
                return true;
            }
            Display::drawConnecting(g_settings.wifiSSID.c_str(), i + (attempt - 1) * ATTEMPT_TICKS);
            delay(500);
        }
        Serial.printf_P(PSTR("[wifi] attempt %d timed out (status=%d), backing off...\n"), attempt, WiFi.status());
        delay(2000);
    }
    Serial.println(F("[wifi] all attempts failed — falling back to AP mode"));
    return false;
}

static void startAPMode() {
    g_apMode = true;
    WiFi.mode(WIFI_AP);
    WiFi.softAP(SETUP_AP_SSID);
    Display::drawSetupMode(SETUP_AP_SSID, WiFi.softAPIP().toString().c_str());
}

// STA is up: mDNS, time, and every fetch job due now.
static void onStaUp() {
    MDNS.begin(deviceHost());
    MDNS.addService("http", "tcp", 80);      // lets the Android app find it via NSD
    // Remember each SNTP sync (the Clock window's Internet tab, P-2026-11-26.22).
    settimeofday_cb([]() { g_ntpLast = (uint32_t)time(nullptr); });
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    Storage::applyTimezone(g_settings);
    for (int i = 0; i < 20 && !timeSynced(); i++) delay(250);
    mainTriggerRefresh();
}

// Stranded in setup-AP mode with saved credentials (e.g. the router was down
// at boot): every 180 s, try the saved network for 20 s while keeping the AP
// up. On success, drop the AP and carry on as a normal boot — no reboot.
static void apStrandRetry(uint32_t now) {
    static uint32_t lastTry = 0, tryStart = 0;
    if (!g_apMode || g_settings.wifiSSID.isEmpty()) return;
    if (tryStart == 0) {
        if (lastTry != 0 && now - lastTry < 180000UL) return;
        if (lastTry == 0) { lastTry = now; return; }   // first window starts at AP entry
        Serial.println(F("[wifi] AP-strand: retrying saved network"));
        WiFi.mode(WIFI_AP_STA);
        WiFi.begin(g_settings.wifiSSID.c_str(), g_settings.wifiPass.c_str());
        tryStart = now;
        return;
    }
    if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0U)) {
        Serial.printf_P(PSTR("[wifi] AP-strand: joined, IP=%s\n"), WiFi.localIP().toString().c_str());
        WiFi.softAPdisconnect(true);
        WiFi.mode(WIFI_STA);
        g_apMode = false;
        tryStart = 0;
        onStaUp();
        refreshScreen(true);
        return;
    }
    if (now - tryStart >= 20000UL) {
        WiFi.disconnect(false);
        WiFi.mode(WIFI_AP);
        tryStart = 0;
        lastTry = now;
    }
}

// ── Device notices ───────────────────────────────────────────────────────────
//
// Short cards (12 s) for things the user should act on: a credential that
// stopped working, a token about to expire, an unused reset credit about to
// lapse. They go through the attention queue as `sys:*` warnings/errors.
// Rate-limited per (provider, reason); deferred, not dropped, at night.

static CredState::NoticeLog g_noticeLog[2];          // 0 = Claude, 1 = Codex

static bool notice(int prov, CredState::NoticeReason r, const char* title, const char* value,
                   const char* sub, uint16_t color) {
    time_t now = time(nullptr);
    if (!CredState::noticeDue(g_noticeLog[prov], r, now)) return false;
    Attention::Item it;
    snprintf_P(it.id, sizeof(it.id), PSTR("sys:%d:%d"), prov, (int)r);
    it.kind = color == Theme::CORAL ? Attention::K_ERROR : Attention::K_WARNING;
    Attention::copyStr(it.title, sizeof(it.title), title);
    Attention::copyStr(it.value, sizeof(it.value), value);
    Attention::copyStr(it.body,  sizeof(it.body),  sub);
    uint32_t an = AttentionQueue::now();
    it.expires = an + 12;
    it.interruptUntil = an + 12;
    if (AttentionQueue::put(it) < 0) return false;
    g_noticeLog[prov].last[r] = now;
    Serial.printf_P(PSTR("[notice] %s %s\n"), title, value);
    return true;
}

static void noticesTick() {
    if (!timeSynced() || nightNow()) return;
    time_t now = time(nullptr);
    char sub[40]; snprintf(sub, sizeof(sub), "cập nhật tại %s.local", deviceHost());
    struct P { const char* title; Cred cred; time_t exp; const ResetGrant* g; } ps[2] = {
        {"KHÓA CLAUDE", g_claude.cred, 0,              &g_claude.resets},
        {"TOKEN CODEX", g_codex.cred,  g_codex.jwtExp, &g_codex.resets},
    };
    for (int i = 0; i < 2; i++) {
        const P& p = ps[i];
        if (CredState::bad(p.cred)) {
            const char* v = p.cred == Cred::EXPIRED ? "HẾT HẠN"
                          : p.cred == Cred::REJECTED ? "BỊ TỪ CHỐI" : "BỊ CHẶN";
            const char* s2 = p.cred == Cred::BLOCKED ? "khóa vẫn tốt - đang thử lại" : sub;
            if (notice(i, CredState::NOTICE_BAD, p.title, v, s2, credColor(p.cred))) return;
        } else if (p.cred == Cred::EXPIRING) {
            long left = (long)(p.exp - now);
            char v[24];
            if (left >= 86400L) snprintf(v, sizeof(v), "CÒN %ld NGÀY", left / 86400L);
            else                snprintf(v, sizeof(v), "CÒN %ld GIỜ", left / 3600L > 0 ? left / 3600L : 1);
            if (notice(i, CredState::NOTICE_EXPIRING, p.title, v, sub, Theme::AMBER)) return;
        }
        // An unused limit-reset credit that lapses within 48 h.
        if (p.g->left && p.g->endsAt > now && p.g->endsAt - now < 48L * 3600L) {
            char v[24]; snprintf(v, sizeof(v), "%u LƯỢT", p.g->left);
            char d[8];  TimeUtil::shortDuration((long)(p.g->endsAt - now), d, sizeof(d));
            char s3[40]; snprintf(s3, sizeof(s3), "chưa dùng - hết hạn sau %s", d);
            const char* who = i == 0 ? "CLAUDE" : "CODEX";
            if (notice(i, CredState::NOTICE_RESET, who, v, s3, Theme::AMBER)) return;
        }
    }
}

// ── Setup / loop ─────────────────────────────────────────────────────────────

void setup() {
    g_heapTotal = ESP.getFreeHeap();     // Task Manager: the heap's size (nothing allocated yet)
    Serial.begin(115200);
    Serial.println(F("\n=== glimmer v" FW_VERSION " ==="));

    Display::begin();
    Storage::begin();          // mount LittleFS first: the boot logo's fonts live there
    Display::drawSplash("đang khởi động...");
    Display::splashWait(400);

    g_settings = Storage::load();
    Display::setBrightness(g_settings.brightness);
    Display::setInvert(g_settings.invertDisplay);
    Weather::begin();
    UsageHistory::begin();
    AttentionQueue::projectsBegin();
    Photos::begin();
    Wallpaper::begin();
    Wallpaper::setMode(g_settings.wallpaperMode);   // P-2026-11-28.30
    Wallpaper::setCenter(g_settings.wallpaperPhoto.c_str());   // P-2026-11-29.39
    XPCore::trayClock() = g_settings.trayClock;
    XPCore::quickLaunch() = g_settings.quickLaunch;   // P-2026-11-29.40
    XPCore::deskShow() = g_settings.deskIcons;
    XPCore::deskByName() = g_settings.deskSort == 1;
    Trash::begin();                                 // P-2026-11-28.32 (after Photos: it re-adopts nothing)
    Api::refreshCred(g_settings, g_claude, g_codex);

    Display::splashStep(millis() / 200);
    if (!tryConnect()) {
        startAPMode();
    } else {
        // Theo XP thật the welcome screen stays up while the session loads
        // (time sync, first fetches) — no boot screen in between.
        Display::drawConnecting(g_settings.wifiSSID.c_str(), 0);
        onStaUp();
    }

    Web::begin(g_settings);
    Cursor::begin();

    if (!g_apMode) {
        applyBrightness();
        refreshScreen(true);
    }
}

void loop() {
    Web::loop();
    if (!g_apMode) MDNS.update();

    uint32_t now = millis();

    apStrandRetry(now);

    // WiFi health check. "Healthy" means associated AND holding a DHCP lease.
    // A DHCP lease-renewal failure (common after ~10-12 h) leaves the link
    // associated — WiFi.status() stays WL_CONNECTED — but with IP 0.0.0.0, so
    // a status-only check never notices and the device silently stops talking
    // to the network. We treat "no IP" as lost too.
    //
    // Recovery is ALWAYS in-place (full RF reset, mirroring tryConnect()) and
    // never ESP.restart(): a software restart does NOT reset the ESP8266 WiFi
    // RF/calibration, so the post-restart connect reliably fails and the device
    // drops into AP mode — stuck there until a physical power-cycle. Retrying in
    // STA forever recovers cleanly whenever WiFi/DHCP returns. The 30 s arm
    // debounces brief glitches so a momentary blip doesn't bounce the radio.
    // (An OTA upload is handled inside a single Web::loop() call, so this
    // never fires mid-upload.)
    {   // P-2026-11-29.44: when the link came up (Trạng thái kết nối › Thời gian)
        const bool up = !g_apMode && WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0U);
        if (!up) g_wifiSince = 0;
        else if (!g_wifiSince) g_wifiSince = now ? now : 1;
    }
    static uint32_t lastWifiCheck = 0;
    static uint32_t wifiRetrySince = 0;
    if (!g_apMode && now - lastWifiCheck >= 10000) {
        lastWifiCheck = now;
        bool healthy = (WiFi.status() == WL_CONNECTED)
                    && (WiFi.localIP() != IPAddress(0U));
        if (!healthy) {
            if (wifiRetrySince == 0) {
                wifiRetrySince = now;
                Serial.printf_P(PSTR("[wifi] unhealthy (status=%d ip=%s), waiting...\n"), WiFi.status(), WiFi.localIP().toString().c_str());
            } else if (now - wifiRetrySince >= 30000) {
                Serial.println(F("[wifi] reconnecting (full RF reset)..."));
                prepareSta(WIFI_STA);
                WiFi.begin(g_settings.wifiSSID.c_str(), g_settings.wifiPass.c_str());
                wifiRetrySince = now;
            }
        } else {
            if (wifiRetrySince != 0) {
                Serial.println(F("[wifi] reconnected"));
                mainTriggerRefresh();
            }
            wifiRetrySince = 0;
        }
    }

    schedulerTick(now);

    // Attention queue: expire once a second; a new interrupt card (or one that
    // became more urgent) takes the screen right away; when nothing holds the
    // screen any more, the rotation resumes immediately.
    static uint32_t lastExpire = 0;
    if (now - lastExpire >= 1000UL) {
        lastExpire = now;
        AttentionQueue::expire();
        AttentionQueue::projectsTick();
        static bool wasIdle = false;                 // idle dim: react within 1 s
        bool idle = idleNow();
        if (idle != wasIdle) { wasIdle = idle; applyBrightness(); }
        static bool wasWake = false;                 // screen off: a waking card lights it
        bool wake = g_screenOff && chAttentionWakesScreen();
        if (wake != wasWake) { wasWake = wake; applyBrightness(); }
    }
    static bool wasAttention = false;
    ChannelCtx ctx = makeCtx();
    bool attention = !g_apMode && chAttentionEnabled(ctx);
    bool interrupt = AttentionQueue::takeInterrupt();
    const char* curName = g_activeCount ? kChannels[g_activeIdx[g_activePtr]].name : "";
    if (attention && (!wasAttention || (interrupt && strcmp(curName, "Attention")))) {
        mainShowChannel("Attention");
        applyBrightness();                   // a dark night wakes for an urgent card
    } else if (!attention && wasAttention) {
        recomputeActive();
        drawActive();
        applyBrightness();
        markSlide(now);
    }
    wasAttention = attention;

    // Every 10 s: night window, staleness and status badges can change what
    // should be on screen (night face in/out) or how it looks (dimmed data).
    static uint32_t lastState = 0;
    static uint32_t stateSig  = 0xFFFFFFFF;
    if (!g_apMode && now - lastState >= 10000UL) {
        lastState = now;
        // Credential state tracks the clock too (a JWT crossing EXPIRING/EXPIRED).
        Api::refreshCred(g_settings, g_claude, g_codex);
        uint32_t sig = (nightNow() ? 1 : 0)
                     | (Api::isStale(g_claude.lastOk, g_settings) ? 2 : 0)
                     | (Api::isStale(g_codex.lastOk, g_settings)  ? 4 : 0)
                     | (Weather::isStale(g_settings)              ? 8 : 0)
                     | ((uint32_t)g_claude.cred << 4) | ((uint32_t)g_codex.cred << 8);
        if (sig != stateSig) {
            // Night and credential changes alter what draw() paints; staleness
            // is handled by the channels' tick().
            bool redraw = ((sig ^ stateSig) & 0xFF1) != 0;
            stateSig = sig;
            applyBrightness();
            refreshScreen(redraw);
        }
    }

    // Once a minute: device notices (token expiring/expired, reset credit
    // about to lapse) as short cards — never at night, never over a user card.
    static uint32_t lastNotice = 0;
    if (!g_apMode && now - lastNotice >= 60000UL) {
        lastNotice = now;
        noticesTick();
    }

    // No channel rotation (P-2026-11-26.14). Boot lands on the desktop as soon
    // as it can show (it needs the clock); a Photo window steps its photos.
    if (!g_apMode && g_wantHome && g_activeCount
        && strcmp(kChannels[g_activeIdx[g_activePtr]].name, "Attention")) {
        for (int i = 0; i < g_activeCount; i++)
            if (!strcmp(kChannels[g_activeIdx[i]].name, "Home")) {
                g_wantHome = false;
                if (i != g_activePtr) { g_activePtr = i; drawActive(); markSlide(now); }
                break;
            }
    }
    if (!g_apMode && photoSlideshow() && g_menu.kind == XPCore::MENU_NONE && now - g_lastSlide >= slideMs()) {
        markSlide(now);
        chPhotoStep(1);
        drawActive();
    }

    // Partial-redraw tick — channels with a tick() callback are called at 5 Hz
    // (every 200 ms) to update only the regions that changed. NO full redraw
    // here — channels handle their own minimal repaints (see channel.h's
    // PARTIAL REDRAW DISCIPLINE comment).
    powerTick(now);
    const bool booting = Control::powerScreen(g_power.p);   // đang tắt máy / boot / welcome own the panel
    if (!booting) drawDueContent(now);
    static uint32_t lastTick = 0;
    if (!g_apMode && !booting && g_activeCount > 0 && !g_contentDue && now - lastTick >= 200) {
        lastTick = now;
        auto tickFn = kChannels[g_activeIdx[g_activePtr]].tick;
        // A context menu is over the window: nothing may paint under / over it.
        if (tickFn && g_menu.kind == XPCore::MENU_NONE && !aboutShown() && !runShown()) { tickFn(makeCtx()); Cursor::overlay(); }
    }
    // P-2026-11-29.45: the caret blinks (500 ms, XP) — only its 1×12 column repaints; a closed Search window lets its
    // state go.
    if (!g_apMode && !booting && (int32_t)(now - g_caretAt) >= 0) {
        g_caretAt = now + 500;
        g_caretOn = !g_caretOn;
        if (runShown() && g_menu.kind == XPCore::MENU_NONE && !g_run->err) { XPRun::caret(*g_run, g_caretOn); Cursor::overlay(); }
        else if (searchOnScreen()) { chSearchCaret(g_caretOn); Cursor::overlay(); }
    }
    // P-2026-11-29.46: Media Player — the frames while it plays and shows; the full screen's bar hides 3 s after the
    // mouse rests (as the slide show); closed (and Video của tôi not shown) → stopped, its state goes.
    // A card (or anything) brought the window back instead of the full screen: the full screen is over.
    if (g_media && g_media->full && !strcmp(mainActiveChannelName(), "Media")) { g_media->full = false; g_mediaBar = false; }
    if (!g_apMode && !booting) mediaPump(now);
    if (g_media && g_media->full && mediaFullOnScreen()) {
        static uint8_t mx = 255, my = 255;
        if (Cursor::seen() && (Cursor::x() != mx || Cursor::y() != my)) {
            const bool first = mx == 255;
            mx = Cursor::x();
            my = Cursor::y();
            if (!first) {
                g_mediaBarUntil = now + MediaCore::kFullBarMs;
                if (!g_mediaBar) { g_mediaBar = true; chMediaFullBar(true); Cursor::overlay(); }
            }
        } else if (g_mediaBar && (int32_t)(now - g_mediaBarUntil) >= 0) {
            g_mediaBar = false;
            repaintRect(0, 212, 240, 28);
        }
    }
    if (g_media && !Control::isOpen(g_windows, XPCore::PROG_MEDIA) && !g_media->full
        && strcmp(mainActiveChannelName(), "Media")
        && !(Control::isOpen(g_windows, XPCore::PROG_EXPLORER) && g_explorerView.place == ExplorerCore::PLACE_VIDEOS)) {
        if (MediaCore::active(*g_media) || g_media->play == MediaCore::ST_PAUSED) MediaNet::cmd("stop");   // XP: closing stops it
        MediaNet::hangUp();
        mediaFrameDrop();
        delete g_media;
        g_media = nullptr;
    }
    // RAM 2026-11-29: a closed game / Máy tính bỏ túi lets its state go (XP: closing loses it).
    auto closed = [](int p) { return !Control::isOpen(g_windows, p) && XPCore::progOf(mainActiveChannelName()) != p; };
    if (g_solBox.p && closed(XPCore::PROG_SOL)) g_solBox.drop();
    if (g_fcBox.p && closed(XPCore::PROG_FREECELL)) g_fcBox.drop();
    if (closed(XPCore::PROG_MINES)) { g_minesBox.drop(); chMinesRelease(); }   // (delete of nothing: a no-op)
    if (g_calcBox.p && closed(XPCore::PROG_CALC)) {
        g_calcBox.drop();
        g_calcView = CalcCore::View();   // the display opens at "0." again
    }
    if (g_search && !Control::isOpen(g_windows, XPCore::PROG_SEARCH) && strcmp(mainActiveChannelName(), "Search")) {
        delete g_search;
        g_search = nullptr;
    }

    // Taskbar ~4 Hz: repaints only a button whose window / look / badge
    // changed, and the tray clock once a minute (no-op on Night).
    static uint32_t lastBar = 0;
    // (Not while the Run box's list reaches over it: the list is on top, as XP's drop-down.)
    if (!g_apMode && !booting && g_menu.kind != XPCore::MENU_TURNOFF && runListBottom() <= Layout::TASKBAR_Y
        && now - lastBar >= 250) {
        lastBar = now;
        Taskbar::update(barState(now), g_settings.clock24h);
        Cursor::overlay();
    }

    // Mouse cursor (R-DK-17): the app's latest position, drawn on top.
    if (!g_apMode) {
        Cursor::poll(now);
        Cursor::setAllowed(cursorAllowed(), repaintRect);
        if (!booting) {
            inputTick();
            pointerTick();
            // Mouse v2: the device picks the cursor's shape (XP's hand over what a click acts on).
            if (Cursor::deviceDriven() && Cursor::mouseMode())
                Cursor::setShape(onScreenHelp() && chHelpOnLink(Cursor::x(), Cursor::y())   // P-.42: a link = the hand
                                     ? CursorCore::SHAPE_HAND : InputCore::shapeAt(inputScene(), Cursor::x(), Cursor::y()));
        }
        Cursor::step(now, repaintRect);
    }

    // Task Manager's samples (P-2026-11-28.28): once a second — CPU = the share not spent in the delay below.
    static uint32_t perfAt = 0, perfUs = 0;
    // Tốc độ cập nhật: Cao 0.5 s, Thường 1 s, Thấp 4 s, Tạm dừng never (no table: it would sit in RAM)
    const uint32_t period = g_tmSpeed == 0 ? 500 : g_tmSpeed == 1 ? 1000 : g_tmSpeed == 2 ? 4000 : 0;
    if (g_perfNow || (period && now - perfAt >= period)) {
        g_perfNow = false;
        const uint32_t us = micros();
        if (perfAt) {
            g_perf.cpu.push(Perf::cpuPct(g_idleUs, us - perfUs));
            g_perf.mem.push(Perf::memPct(ESP.getFreeHeap(), g_heapTotal));
            g_perf.net.push(WiFi.status() == WL_CONNECTED ? Perf::rssiPct(WiFi.RSSI()) : 0);
            g_perfSeq++;
        }
        perfAt = now;
        perfUs = us;
        g_idleUs = 0;
    }
    const uint32_t idle0 = micros();
    delay(10);
    g_idleUs += micros() - idle0;
}

// Settings were saved from the web UI: apply what can change at runtime.
void mainSettingsChanged() {
    // A newly pasted key/token is fetched right away, not at the next interval.
    if (Api::refreshCred(g_settings, g_claude, g_codex)) mainTriggerRefresh();
    Display::setInvert(g_settings.invertDisplay);
    Wallpaper::setMode(g_settings.wallpaperMode);      // P-2026-11-28.30
    Wallpaper::setCenter(g_settings.wallpaperPhoto.c_str());   // P-2026-11-29.39
    // Hiện đồng hồ (P-.39), Khởi chạy nhanh (P-.40): the taskbar's layout changes — drawn again.
    if (XPCore::trayClock() != g_settings.trayClock || XPCore::quickLaunch() != g_settings.quickLaunch) {
        XPCore::trayClock() = g_settings.trayClock;
        XPCore::quickLaunch() = g_settings.quickLaunch;
        if (Taskbar::shown()) { Taskbar::draw(barState(millis()), g_settings.clock24h); Cursor::overlay(); }
    }
    if (XPCore::deskShow() != g_settings.deskIcons || XPCore::deskByName() != (g_settings.deskSort == 1)) {
        XPCore::deskShow() = g_settings.deskIcons;   // P-2026-11-29.40: the desktop's icons
        XPCore::deskByName() = g_settings.deskSort == 1;
        if (g_activeCount && isHome(kChannels[g_activeIdx[g_activePtr]].name) && g_menu.kind == XPCore::MENU_NONE) {
            drawActive();
            Cursor::overlay();
        }
    }
    Storage::applyTimezone(g_settings);
    applyBrightness();
    if (!g_apMode) refreshScreen(true);
}

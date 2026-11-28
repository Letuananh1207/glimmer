#pragma once
// Xếp bài — XP Solitaire, draw one, click mode (P-2026-11-29.35, screen_specs §17 XP-Sol). The device keeps the game:
// pure, host-tested. All 52 cards sit in one array, pile after pile (13 piles: stock, waste, 4 foundations,
// 7 tableau columns), so the whole game is ~90 bytes of RAM.
#include <stdint.h>
#include <string.h>

namespace Sol {

// A card: suit · 13 + rank − 1. Suits: 0 ♠, 1 ♥, 2 ♣, 3 ♦ (♥ ♦ red).
inline int rank(uint8_t c) { return c % 13 + 1; }
inline int suit(uint8_t c) { return c / 13; }
inline bool red(uint8_t c) { return suit(c) == 1 || suit(c) == 3; }

enum Pile : uint8_t { P_STOCK, P_WASTE, P_FOUND0, P_TAB0 = 6, P_COUNT = 13 };
inline bool isFound(int p) { return p >= P_FOUND0 && p < P_TAB0; }
inline bool isTab(int p) { return p >= P_TAB0 && p < P_COUNT; }

enum Box : uint8_t { BOX_NONE, BOX_WIN, BOX_STUCK };

struct Game {
    uint8_t cards[52];
    uint8_t start[P_COUNT + 1];   // pile p = cards[start[p] .. start[p + 1])
    uint8_t down[7];              // face-down cards at the bottom of each tableau column
    int16_t score = 0;
    uint16_t secs = 0;            // the clock runs from the first move
    bool started = false;
    int8_t selPile = -1, selIdx = -1;   // the selected run: pile, index of its first card within the pile
    uint8_t box = BOX_NONE;       // the "Bạn thắng!" / "Hết nước đi." box is up
    bool stuckSeen = false;       // the stuck box was answered Không: not again until something changes
};

inline int size(const Game& g, int p) { return g.start[p + 1] - g.start[p]; }
inline uint8_t at(const Game& g, int p, int i) { return g.cards[g.start[p] + i]; }
inline int top(const Game& g, int p) { const int n = size(g, p); return n ? at(g, p, n - 1) : -1; }
inline int downOf(const Game& g, int p) { return isTab(p) ? g.down[p - P_TAB0] : 0; }

// Move the last [n] cards of [from] onto [to] (order kept).
inline void moveRun(Game& g, int from, int n, int to) {
    if (from == to || n <= 0) return;
    uint8_t run[52];
    const int s = g.start[from + 1] - n;
    memcpy(run, g.cards + s, n);
    // take them out: shift everything after them down
    memmove(g.cards + s, g.cards + s + n, 52 - (s + n));
    for (int p = from + 1; p <= P_COUNT; p++) g.start[p] -= n;
    // put them at the end of [to]: shift everything after it up
    const int e = g.start[to + 1];
    memmove(g.cards + e + n, g.cards + e, 52 - n - e);
    memcpy(g.cards + e, run, n);
    for (int p = to + 1; p <= P_COUNT; p++) g.start[p] += n;
}

// A new deal: [rnd](n) → 0..n−1. Column k gets k + 1 cards, k face down; the 24 others are the stock.
template <typename Rnd>
inline void deal(Game& g, Rnd rnd) {
    g = Game();
    uint8_t deck[52];
    for (int i = 0; i < 52; i++) deck[i] = (uint8_t)i;
    for (int i = 51; i > 0; i--) { const int j = rnd(i + 1); const uint8_t t = deck[i]; deck[i] = deck[j]; deck[j] = t; }
    int k = 0;
    // stock first (24), waste / foundations empty, then the columns
    g.start[P_STOCK] = 0;
    for (int i = 0; i < 24; i++) g.cards[k++] = deck[28 + i];
    for (int p = P_WASTE; p < P_TAB0; p++) g.start[p] = 24;
    int d = 0;
    for (int c = 0; c < 7; c++) {
        g.start[P_TAB0 + c] = (uint8_t)k;
        for (int i = 0; i <= c; i++) g.cards[k++] = deck[d++];
        g.down[c] = (uint8_t)c;
    }
    g.start[P_COUNT] = 52;
}

// Can card [c] go onto pile [p] (as the first card of a run)?
inline bool fits(const Game& g, uint8_t c, int p, int runLen) {
    const int t = top(g, p);
    if (isFound(p)) {
        if (runLen != 1) return false;
        return t < 0 ? rank(c) == 1 : suit(t) == suit(c) && rank(c) == rank(t) + 1;
    }
    if (isTab(p)) {
        if (t < 0) return rank(c) == 13;
        if (size(g, p) <= downOf(g, p)) return false;   // a face-down top must be turned first
        return red(t) != red(c) && rank(c) == rank(t) - 1;
    }
    return false;
}

inline void addScore(Game& g, int d) { g.score += d; if (g.score < 0) g.score = 0; }

inline bool won(const Game& g) {
    int n = 0;
    for (int p = P_FOUND0; p < P_TAB0; p++) n += size(g, p);
    return n == 52;
}

// Any move left (XP: the game cannot go on)? Stock and waste cycle, so any of their cards counts.
inline bool anyMove(const Game& g) {
    for (int c = 0; c < 7; c++) {
        const int p = P_TAB0 + c, n = size(g, p);
        if (n && n <= g.down[c]) return true;                          // a card to turn
        for (int i = g.down[c]; i < n; i++) {
            const uint8_t card = at(g, p, i);
            for (int q = P_FOUND0; q < P_COUNT; q++)
                if (q != p && fits(g, card, q, i == n - 1 ? 1 : 2)) {
                    if (isTab(q) && i == 0 && size(g, q) == 0) continue;   // a whole column to an empty one: no gain
                    return true;
                }
        }
    }
    for (int p = P_STOCK; p <= P_WASTE; p++)
        for (int i = 0; i < size(g, p); i++)
            for (int q = P_FOUND0; q < P_COUNT; q++) if (fits(g, at(g, p, i), q, 1)) return true;
    return false;
}

// After a move: won → the win box; no move left → the stuck box (once).
inline void settle(Game& g) {
    if (won(g)) { g.box = BOX_WIN; return; }
    if (!g.stuckSeen && !anyMove(g)) g.box = BOX_STUCK;
}

// ── geometry (P-2026-11-29.35 / .36): columns x = 5 + 33k, top row y 44, tableau from y 90 ──
// XP's menu bar: Trò chơi (8 characters) · Trợ giúp (8).
constexpr uint8_t kMenuChars[2] = {8, 8};
constexpr int kCardW = 30, kCardH = 40, kTopY = 44, kTabY = 90, kBottom = 196;   // P-2026-11-29.36: under the menu bar   // kBottom: the status bar (exclusive)
inline int colX(int k) { return 5 + 33 * k; }
// The pile's column: stock 0, waste 1, foundations 3..6, tableau 0..6.
inline int pileCol(int p) { return p == P_STOCK ? 0 : p == P_WASTE ? 1 : isFound(p) ? 3 + (p - P_FOUND0) : p - P_TAB0; }
// The face-up step of column [c]: 12, less (≥ 8, the design) when the column would run past y 195; only the longest
// columns (6 face down + 13 face up) need less than 8 — down to 5, so the bottom still stays above the status bar.
// P-2026-11-29.36 (the table 18 px lower under the menu bar): when even 5 is too much, the face-down cards close up
// to 2 px and the face-up step goes down to 2 — only the longest columns ever need it.
inline int downStep(const Game& g, int c) {
    const int p = P_TAB0 + c, n = size(g, p), d = g.down[c], up = n - d;
    if (up <= 1) return 4;
    return (kBottom - kCardH - kTabY - 4 * d) / (up - 1) >= 5 ? 4 : 2;
}
inline int upStep(const Game& g, int c) {
    const int p = P_TAB0 + c, n = size(g, p), d = g.down[c], up = n - d;
    if (up <= 1) return 12;
    const int room = kBottom - kCardH - kTabY - downStep(g, c) * d;
    int s = room / (up - 1);
    return s > 12 ? 12 : s < 2 ? 2 : s;
}
inline int cardY(const Game& g, int c, int i) {
    const int d = g.down[c], ds = downStep(g, c);
    return i < d ? kTabY + ds * i : kTabY + ds * d + upStep(g, c) * (i - d);
}
// The bottom of column [c] as drawn (its last card's bottom), at least one card high.
inline int colBottom(const Game& g, int c) {
    const int n = size(g, P_TAB0 + c);
    return (n ? cardY(g, c, n - 1) : kTabY) + kCardH;
}

// What (x, y) is over: pile, card index (−1 = the empty place / a pile's top row slot), else pile −1.
struct Spot { int8_t pile = -1, idx = -1; };
inline Spot spotAt(const Game& g, int x, int y) {
    Spot s;
    int k = -1;
    for (int c = 0; c < 7; c++) if (x >= colX(c) && x < colX(c) + kCardW) k = c;
    if (k < 0) return s;
    if (y >= kTopY && y < kTopY + kCardH) {
        if (k == 2) return s;
        s.pile = (int8_t)(k == 0 ? P_STOCK : k == 1 ? P_WASTE : P_FOUND0 + (k - 3));
        s.idx = (int8_t)(size(g, s.pile) - 1);
        return s;
    }
    const int p = P_TAB0 + k, n = size(g, p);
    if (y < kTabY || y >= colBottom(g, k)) return s;
    s.pile = (int8_t)p;
    for (int i = n - 1; i >= 0; i--)
        if (y >= cardY(g, k, i)) { s.idx = (int8_t)i; break; }
    return s;
}

// ── moves (XP Standard scoring) ──
inline void unselect(Game& g) { g.selPile = g.selIdx = -1; }

// Turn the face-down top of column [c] (+5).
inline void turnUp(Game& g, int c) {
    const int n = size(g, P_TAB0 + c);
    if (n && g.down[c] >= n) { g.down[c] = (uint8_t)(n - 1); addScore(g, 5); }
}

// Move the selected run onto [to]: true when it went.
inline bool place(Game& g, int to) {
    const int from = g.selPile;
    if (from < 0 || from == to) return false;
    const int n = size(g, from) - g.selIdx;
    const uint8_t c = at(g, from, g.selIdx);
    if (!fits(g, c, to, n)) return false;
    moveRun(g, from, n, to);
    if (isFound(to)) addScore(g, 10);
    else if (from == P_WASTE) addScore(g, 5);
    else if (isFound(from)) addScore(g, -15);
    unselect(g);
    g.stuckSeen = false;
    return true;
}

// Card [c] of pile [p] (top) up to a foundation that takes it.
inline int foundationFor(const Game& g, uint8_t c) {
    for (int q = P_FOUND0; q < P_TAB0; q++) if (fits(g, c, q, 1)) return q;
    return -1;
}

// A click at (x, y) ([dbl] = the second of a double click). Returns true when something changed.
inline bool click(Game& g, int x, int y, bool dbl) {
    if (g.box) return false;
    const Spot s = spotAt(g, x, y);
    if (s.pile < 0) { const bool had = g.selPile >= 0; unselect(g); return had; }
    g.started = true;
    if (s.pile == P_STOCK) {                       // draw one / the waste back (−100)
        unselect(g);
        if (size(g, P_STOCK)) moveRun(g, P_STOCK, 1, P_WASTE);
        else if (size(g, P_WASTE)) {
            while (size(g, P_WASTE)) moveRun(g, P_WASTE, 1, P_STOCK);
            addScore(g, -100);
        }
        g.stuckSeen = false;
        settle(g);
        return true;
    }
    const int n = size(g, s.pile);
    // A face-down top: turn it.
    if (isTab(s.pile) && n && s.idx == n - 1 && n <= g.down[s.pile - P_TAB0]) {
        unselect(g);
        turnUp(g, s.pile - P_TAB0);
        settle(g);
        return true;
    }
    // Double click on a top card: up to a foundation.
    if (dbl && s.idx >= 0 && s.idx == n - 1 && !isFound(s.pile)) {
        const int q = foundationFor(g, at(g, s.pile, s.idx));
        if (q >= 0) {
            g.selPile = s.pile; g.selIdx = s.idx;
            place(g, q);
            settle(g);
            return true;
        }
    }
    if (g.selPile >= 0) {                          // a run is selected: here = where it goes
        const bool same = g.selPile == s.pile;
        if (!same && place(g, s.pile)) { settle(g); return true; }
        unselect(g);                               // not a legal place: drop the selection (XP)
        return true;
    }
    // Select a face-up card (waste / foundation: the top; tableau: from that card down).
    if (s.idx < 0) return false;
    if (s.pile == P_WASTE || isFound(s.pile)) { if (s.idx != n - 1) return false; }
    else if (s.idx < g.down[s.pile - P_TAB0]) return false;
    g.selPile = s.pile;
    g.selIdx = s.idx;
    return true;
}

// One second of play: the clock, and XP Standard's −2 every 10 s.
inline void second(Game& g) {
    if (!g.started || g.box == BOX_WIN) return;
    if (g.secs < 3599) g.secs++;
    if (g.secs % 10 == 0) addScore(g, -2);
}

// The box: Có (new game: the caller deals) / Không (the box goes; the stuck box does not come back by itself).
inline void boxNo(Game& g) { if (g.box == BOX_STUCK) g.stuckSeen = true; g.box = BOX_NONE; }

}  // namespace Sol

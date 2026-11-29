#pragma once
// FreeCell — XP's FreeCell (P-2026-11-29.41, screen_specs §17 XP-FreeCell). The device keeps the game: pure,
// host-tested. As Xếp bài (sol_core.h) all 52 cards sit in one array, pile after pile — 4 free cells, 4 foundations,
// 8 columns — plus one snapshot for Hoàn tác (~150 B of RAM).
//
// Deals are Microsoft's (#1–32000): seed = the game number, LCG seed × 214013 + 2531011, card = rand % cards left,
// swapped with the last; card i goes to column i % 8. Game #1's first row: J♦ 2♦ 9♥ J♣ 5♦ 7♥ 7♣ 5♥.
//
//   cells / foundations  y 44, columns k 0–3 / 4–7 at x 4 + 29k; cards 28×38
//   columns               from y 90, 12 px apart; a long column steps (211 − 38 − 90) / (n − 1)
#include <stdint.h>
#include <string.h>

namespace FreeCell {

// A card: suit · 13 + rank − 1 (as Xếp bài). Suits: 0 ♠, 1 ♥, 2 ♣, 3 ♦ (♥ ♦ red).
inline int rank(uint8_t c) { return c % 13 + 1; }
inline int suit(uint8_t c) { return c / 13; }
inline bool red(uint8_t c) { return suit(c) == 1 || suit(c) == 3; }

enum Pile : uint8_t { P_CELL0 = 0, P_FOUND0 = 4, P_COL0 = 8, P_COUNT = 16 };
inline bool isCell(int p) { return p >= P_CELL0 && p < P_FOUND0; }
inline bool isFound(int p) { return p >= P_FOUND0 && p < P_COL0; }
inline bool isCol(int p) { return p >= P_COL0 && p < P_COUNT; }

enum Box : uint8_t { BOX_NONE, BOX_WIN, BOX_LOST, BOX_EMPTY_COL };

// The cards and where each pile starts — what Hoàn tác puts back.
struct Table { uint8_t cards[52]; uint8_t start[P_COUNT + 1]; };
// No member defaults (a struct with them is copied from a RAM template on the ESP8266): `Game g{};`.
struct Game {
    Table t;
    Table undo;                 // the table before the last move (Hoàn tác, one step)
    uint16_t number;            // the deal, 1..32000 (0 = none yet)
    int8_t sel;                 // the pile selected (its bottom card), −1 = none
    uint8_t box;                // Box
    bool canUndo, stuckSeen;    // stuckSeen: Không answered — not asked again until something changes
    int8_t emptyFrom, emptyTo;  // BOX_EMPTY_COL: the move it asks about
};

inline int size(const Table& t, int p) { return t.start[p + 1] - t.start[p]; }
inline uint8_t at(const Table& t, int p, int i) { return t.cards[t.start[p] + i]; }
inline int top(const Table& t, int p) { const int n = size(t, p); return n ? at(t, p, n - 1) : -1; }
inline int size(const Game& g, int p) { return size(g.t, p); }
inline int top(const Game& g, int p) { return top(g.t, p); }

inline void moveRun(Table& t, int from, int n, int to) {
    if (from == to || n <= 0) return;
    uint8_t run[13];
    if (n > 13) n = 13;
    const int s = t.start[from + 1] - n;
    memcpy(run, t.cards + s, n);
    memmove(t.cards + s, t.cards + s + n, 52 - (s + n));
    for (int p = from + 1; p <= P_COUNT; p++) t.start[p] -= n;
    const int e = t.start[to + 1];
    memmove(t.cards + e + n, t.cards + e, 52 - n - e);
    memcpy(t.cards + e, run, n);
    for (int p = to + 1; p <= P_COUNT; p++) t.start[p] += n;
}

// Microsoft's deal [number] (1..32000).
inline void deal(Game& g, uint16_t number) {
    g = Game{};
    g.number = number;
    g.sel = -1;
    uint8_t deck[52];
    for (int i = 0; i < 52; i++) deck[i] = (uint8_t)i;   // Microsoft's order: rank × 4 + suit (♣ ♦ ♥ ♠)
    static const uint8_t kSuit[4] = {2, 3, 1, 0};        // → ours (♠ ♥ ♣ ♦)
    uint8_t col[8][7];
    uint8_t len[8] = {};
    uint32_t seed = number;
    for (int i = 0, left = 52; i < 52; i++, left--) {
        seed = (seed * 214013u + 2531011u) & 0x7FFFFFFFu;
        const int j = (int)((seed >> 16) % (uint32_t)left);
        const uint8_t m = deck[j];
        deck[j] = deck[left - 1];
        const int k = i % 8;
        col[k][len[k]++] = (uint8_t)(kSuit[m % 4] * 13 + m / 4);
    }
    int n = 0;
    for (int p = 0; p < P_COL0; p++) g.t.start[p] = 0;
    for (int k = 0; k < 8; k++) {
        g.t.start[P_COL0 + k] = (uint8_t)n;
        for (int i = 0; i < len[k]; i++) g.t.cards[n++] = col[k][i];
    }
    g.t.start[P_COUNT] = 52;
}

inline int left(const Game& g) {   // Còn lại: cards not on the foundations
    int n = 52;
    for (int p = P_FOUND0; p < P_COL0; p++) n -= size(g, p);
    return n;
}
inline int freeCells(const Game& g) { int n = 0; for (int p = P_CELL0; p < P_FOUND0; p++) n += !size(g, p); return n; }
inline int emptyCols(const Game& g) { int n = 0; for (int p = P_COL0; p < P_COUNT; p++) n += !size(g, p); return n; }
// Cards one move may carry: (free cells + 1) × 2^(empty columns), the target not counted when it is empty itself.
inline int maxRun(const Game& g, bool toEmpty) {
    int e = emptyCols(g) - (toEmpty ? 1 : 0);
    if (e < 0) e = 0;
    return (freeCells(g) + 1) << e;
}
// [a] goes on [b] in a column: one rank lower, the other colour.
inline bool stacks(uint8_t a, uint8_t b) { return rank(a) + 1 == rank(b) && red(a) != red(b); }
// The ordered run at the bottom of a column (alternating colours, descending).
inline int runLen(const Game& g, int p) {
    const int n = size(g, p);
    if (!n) return 0;
    int k = 1;
    while (k < n && stacks(at(g.t, p, n - k), at(g.t, p, n - k - 1))) k++;
    return k;
}
inline bool toFoundation(const Game& g, uint8_t c, int f) {
    const int t = top(g, f);
    return t < 0 ? rank(c) == 1 : suit(t) == suit(c) && rank(t) + 1 == rank(c);
}
// How many cards [from] → [to] moves (0 = not allowed). An empty column takes the longest run that may move.
inline int movable(const Game& g, int from, int to) {
    if (from == to || !size(g, from) || isFound(from)) return 0;
    const uint8_t c = (uint8_t)top(g, from);
    if (isCell(to)) return size(g, to) ? 0 : 1;
    if (isFound(to)) return toFoundation(g, c, to) ? 1 : 0;
    const int run = isCol(from) ? runLen(g, from) : 1;
    if (!size(g, to)) { const int m = maxRun(g, true); return run < m ? run : m; }
    const uint8_t t = (uint8_t)top(g, to), cap = (uint8_t)maxRun(g, false);
    for (int k = 1; k <= run && k <= cap; k++)
        if (stacks(at(g.t, from, size(g, from) - k), t)) return k;
    return 0;
}

// XP: a card goes up by itself when no card still needs it — an ace or a 2, or both foundations of the other colour
// already hold its rank − 1. Repeats; returns how many went up.
inline int autoUp(Game& g) {
    int moved = 0;
    for (bool again = true; again;) {
        again = false;
        for (int p = P_CELL0; p < P_COUNT && !again; p++) {
            if (isFound(p) || !size(g, p)) continue;
            const uint8_t c = (uint8_t)top(g, p);
            int low = 99;   // the lowest foundation of the other colour
            for (int s = 0; s < 4; s++) {
                if ((s == 1 || s == 3) == red(c)) continue;
                int r = 0;
                for (int f = P_FOUND0; f < P_COL0; f++) if (size(g, f) && suit((uint8_t)top(g, f)) == s) r = rank((uint8_t)top(g, f));
                if (r < low) low = r;
            }
            if (rank(c) > 2 && low < rank(c) - 1) continue;
            for (int f = P_FOUND0; f < P_COL0; f++)
                if (toFoundation(g, c, f)) { moveRun(g.t, p, 1, f); moved++; again = true; break; }
        }
    }
    return moved;
}

// Any move left (XP's "no more moves")?
inline bool anyMove(const Game& g) {
    for (int from = P_CELL0; from < P_COUNT; from++) {
        if (isFound(from) || !size(g, from)) continue;
        for (int to = P_CELL0; to < P_COUNT; to++) {
            if (to == from) continue;
            if (isCell(to) && isCell(from)) continue;   // cell to cell changes nothing
            if (isCol(to) && !size(g, to) && isCol(from) && size(g, from) == runLen(g, from)) continue;   // the same
            if (movable(g, from, to)) return true;
        }
    }
    return false;
}

// After a move: the cards go up, then a win / no move left raises its box.
inline void settle(Game& g) {
    autoUp(g);
    g.sel = -1;
    if (!left(g)) { g.box = BOX_WIN; return; }
    if (!anyMove(g) && !g.stuckSeen) g.box = BOX_LOST;
}
// Move [n] cards [from] → [to] (checked by the caller), Hoàn tác remembers the table before.
inline void doMove(Game& g, int from, int to, int n) {
    g.undo = g.t;
    g.canUndo = true;
    g.stuckSeen = false;
    moveRun(g.t, from, n, to);
    settle(g);
}
inline void undo(Game& g) {
    if (!g.canUndo) return;
    g.t = g.undo;
    g.canUndo = false;
    g.sel = -1;
    g.box = BOX_NONE;
}

// ── Geometry ──
constexpr int kCardW = 28, kCardH = 38, kTopY = 44, kColY = 90, kStep = 12, kBottom = 211;
inline int pileX(int p) { return 4 + 29 * (isCol(p) ? p - P_COL0 : p); }
inline int stepOf(int n) {
    if (n <= 1) return kStep;
    const int s = (kBottom - kCardH - kColY) / (n - 1);
    return s < kStep ? s : kStep;
}
inline int cardY(const Game& g, int p, int i) { return kColY + stepOf(size(g, p)) * i; }
// The pile under (x, y): a cell / foundation (y 44–81) or a column (y ≥ 90), −1 none.
inline int pileAt(int x, int y) {
    if (x < 4 || x >= 4 + 29 * 8) return -1;
    const int k = (x - 4) / 29;
    if (x - 4 - 29 * k >= kCardW) return -1;
    if (y >= kTopY && y < kTopY + kCardH) return k;   // 0–3 cells, 4–7 foundations
    if (y >= kColY && y < kBottom + 2) return P_COL0 + k;
    return -1;
}

// ── Clicks (XP's FreeCell, click mode): pick the bottom card of a column / a cell, then where it goes ──
enum Result : uint8_t { R_NONE, R_SELECT, R_MOVED, R_DESELECT, R_ASK_EMPTY };
inline uint8_t click(Game& g, int x, int y, bool dbl) {
    const int p = pileAt(x, y);
    if (g.box) return R_NONE;
    if (dbl && p >= 0 && (isCol(p) || isCell(p)) && size(g, p) && isCol(p)) {   // XP: double click → a free cell
        for (int c = P_CELL0; c < P_FOUND0; c++)
            if (!size(g, c)) { doMove(g, p, c, 1); return R_MOVED; }
        return R_NONE;
    }
    if (g.sel < 0) {
        if (p < 0 || isFound(p) || !size(g, p)) return R_NONE;
        g.sel = (int8_t)p;
        return R_SELECT;
    }
    const int from = g.sel;
    if (p < 0 || p == from) { g.sel = -1; return R_DESELECT; }
    const int n = movable(g, from, p);
    if (!n) {   // XP says "That move is not allowed" — here the card just lets go; another card is picked instead
        g.sel = -1;
        if (!isFound(p) && size(g, p)) { g.sel = (int8_t)p; return R_SELECT; }
        return R_DESELECT;
    }
    if (isCol(p) && !size(g, p) && n > 1) {   // XP's "Move to Empty Column": the whole run or one card?
        g.box = BOX_EMPTY_COL;
        g.emptyFrom = (int8_t)from;
        g.emptyTo = (int8_t)p;
        return R_ASK_EMPTY;
    }
    doMove(g, from, p, n);
    return R_MOVED;
}
// The empty-column box: Cả dãy (whole) or Một lá.
inline void answerEmpty(Game& g, bool whole) {
    const int from = g.emptyFrom, to = g.emptyTo;
    g.box = BOX_NONE;
    const int n = whole ? movable(g, from, to) : 1;
    if (n) doMove(g, from, to, n);
    else g.sel = -1;
}

}  // namespace FreeCell

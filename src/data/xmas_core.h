// Christmas on the Claude window (P-2026-12-22.48, screen_specs §6 XP-Xmas): the season, the
// string of lights, where the hat goes. Pure: no Arduino, unit-tested on native.
// The hats' bitmaps: src/ui/xmas_bits.h (tools/xmasbits.py).
#pragma once
#include <stdint.h>

namespace XmasCore {

// 1 December to the end of 1 January, local time; never before the clock is synced.
inline bool inSeason(bool synced, int month /* 1-12 */, int day) {
    return synced && (month == 12 || (month == 1 && day == 1));
}

// ── Lights: x 2..237, y 22..28. The wire sags 2 px every 24 px (round(2 sin(πt/24)), no libm);
// a bulb (3×1 cap at y 25, 3×3 glass at y 26) hangs in the middle of each span.
constexpr int kX0 = 2, kX1 = 238, kY = 22, kH = 8, kSpan = 24, kBulbs = 10, kCapY = 25, kGlassY = 26;
inline int wireY(int x) {
    const int t = (x - kX0) % kSpan;
    return kY + (t < 2 || t > 22 ? 0 : t < 7 || t > 17 ? 1 : 2);
}
constexpr int bulbX(int k) { return kX0 + k * kSpan + 11; }

// ── Clawd at work: the hat is drawn for the typing pose (head top at row 4, column 8 of the
// 4-px grid); in the intro it follows his head. Shift in px for a ClawdWorkBits frame slot.
struct Shift { int8_t dx, dy; };
constexpr int kHatBottom = 46;                 // first y under the typing hat
inline Shift workHat(int slot) {
    if (slot >= 9) return {0, 0};              // sitting, typing
    if (slot == 8) return {4, -8};             // the hop
    if (slot == 1 || slot == 2) return {8, 0}; // the wiggle, crouched
    return {8, -4};                            // standing
}

}  // namespace XmasCore

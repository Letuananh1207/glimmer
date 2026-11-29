#pragma once
// UTF-8 helpers for fixed char buffers. The UI is Vietnamese, so most
// accented letters are 2–3 bytes: a byte-wise cut can leave half a
// character, which TFT_eSPI decodes as garbage. Pure C — host-testable.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace Utf8 {

inline bool isCont(char c) { return ((uint8_t)c & 0xC0) == 0x80; }

// Drop a trailing incomplete sequence (e.g. after snprintf truncation).
inline void trimPartial(char* s) {
    size_t n = strlen(s);
    if (!n) return;
    size_t lead = n - 1;
    while (lead > 0 && isCont(s[lead])) lead--;
    uint8_t b = (uint8_t)s[lead];
    size_t want = b < 0x80 ? 1 : (b & 0xE0) == 0xC0 ? 2 : (b & 0xF0) == 0xE0 ? 3
                : (b & 0xF8) == 0xF0 ? 4 : 1;
    if (n - lead < want) s[lead] = '\0';
}

// Byte index where the code point before `n` starts (n > 0).
inline size_t prevChar(const char* s, size_t n) {
    if (!n) return 0;
    do { n--; } while (n > 0 && isCont(s[n]));
    return n;
}

// snprintf("%s") that never splits a character.
inline void copy(char* dst, size_t n, const char* src) {
    if (!n) return;
    snprintf(dst, n, "%s", src ? src : "");
    trimPartial(dst);
}

// Case mapping for ASCII + every Vietnamese letter, in place. Each pair has
// the same UTF-8 length (Latin-1 à↔À, Latin Ext-A ă đ ĩ ũ ơ ư, and the
// U+1EA0–1EF9 block where upper = even), so the buffer never grows.
inline uint32_t caseMap(uint32_t c, bool toUpper) {
    if (c < 0x80) {
        if (toUpper && c >= 'a' && c <= 'z') return c - 32;
        if (!toUpper && c >= 'A' && c <= 'Z') return c + 32;
        return c;
    }
    if (c >= 0xC0 && c <= 0xFE && c != 0xD7 && c != 0xF7 && c != 0xDF)
        return toUpper ? (c & ~0x20u) : (c | 0x20u);
    if (c == 0x102 || c == 0x103 || c == 0x110 || c == 0x111 ||     // Ă ă Đ đ
        c == 0x128 || c == 0x129 || c == 0x168 || c == 0x169 ||     // Ĩ ĩ Ũ ũ
        (c >= 0x1EA0 && c <= 0x1EF9))
        return toUpper ? (c & ~1u) : (c | 1u);
    if (c == 0x1A0 || c == 0x1A1) return toUpper ? 0x1A0 : 0x1A1;   // Ơ ơ
    if (c == 0x1AF || c == 0x1B0) return toUpper ? 0x1AF : 0x1B0;   // Ư ư
    return c;
}

inline void mapCase(char* s, bool toUpper, bool skipFirst = false) {
    uint8_t* p = (uint8_t*)s;
    bool first = true;
    while (*p) {
        uint32_t c; int len;
        if (*p < 0x80)                                         { c = *p; len = 1; }
        else if ((*p & 0xE0) == 0xC0 && isCont((char)p[1]))   { c = ((*p & 0x1Fu) << 6) | (p[1] & 0x3F); len = 2; }
        else if ((*p & 0xF0) == 0xE0 && isCont((char)p[1]) && isCont((char)p[2]))
            { c = ((*p & 0x0Fu) << 12) | ((p[1] & 0x3Fu) << 6) | (p[2] & 0x3F); len = 3; }
        else { p++; first = false; continue; }                // 4-byte / malformed: leave
        if (!(skipFirst && first)) {
            uint32_t m = caseMap(c, toUpper);
            if (len == 1)      p[0] = (uint8_t)m;
            else if (len == 2) { p[0] = (uint8_t)(0xC0 | (m >> 6)); p[1] = (uint8_t)(0x80 | (m & 0x3F)); }
            else { p[0] = (uint8_t)(0xE0 | (m >> 12)); p[1] = (uint8_t)(0x80 | ((m >> 6) & 0x3F));
                   p[2] = (uint8_t)(0x80 | (m & 0x3F)); }
        }
        first = false;
        p += len;
    }
}

// P-2026-11-29.45 (Chạy, Tìm kiếm): a letter without its Vietnamese marks, lower case ('a'..'z'), else 0 — Latin-1
// à..ý, ă đ ĩ ũ ơ ư and the U+1EA0–1EF9 block (ạ..ỷ: a 24, e 16, i 4, o 24, u 14, y 8 in a row).
inline char baseLetter(uint32_t c) {
    if (c < 0x80) return c >= 'A' && c <= 'Z' ? (char)(c + 32) : (char)c;
    if (c >= 0xC0 && c <= 0xFE && c != 0xD7 && c != 0xF7) {
        const uint32_t l = c | 0x20u;   // à..þ
        if (l <= 0xE5) return 'a';
        if (l == 0xE7) return 'c';
        if (l >= 0xE8 && l <= 0xEB) return 'e';
        if (l >= 0xEC && l <= 0xEF) return 'i';
        if (l == 0xF1) return 'n';
        if (l >= 0xF2 && l <= 0xF6) return 'o';
        if (l >= 0xF9 && l <= 0xFC) return 'u';
        if (l == 0xFD) return 'y';
        return 0;
    }
    if (c == 0x102 || c == 0x103) return 'a';
    if (c == 0x110 || c == 0x111) return 'd';
    if (c == 0x128 || c == 0x129) return 'i';
    if (c == 0x168 || c == 0x169 || c == 0x1AF || c == 0x1B0) return 'u';
    if (c == 0x1A0 || c == 0x1A1) return 'o';
    if (c >= 0x1EA0 && c <= 0x1EB7) return 'a';
    if (c >= 0x1EB8 && c <= 0x1EC7) return 'e';
    if (c >= 0x1EC8 && c <= 0x1ECB) return 'i';
    if (c >= 0x1ECC && c <= 0x1EE3) return 'o';
    if (c >= 0x1EE4 && c <= 0x1EF1) return 'u';
    if (c >= 0x1EF2 && c <= 0x1EF9) return 'y';
    return 0;
}
// [s] folded into [out] (n bytes, NUL-ended): lower case, Vietnamese marks dropped ("Dò Mìn" → "do min"); a letter
// with no ASCII base is kept as '?'. Returns the length.
inline size_t fold(const char* s, char* out, size_t n) {
    if (!n) return 0;
    const uint8_t* p = (const uint8_t*)(s ? s : "");
    size_t k = 0;
    while (*p && k + 1 < n) {
        uint32_t c;
        int len;
        if (*p < 0x80)                                        { c = *p; len = 1; }
        else if ((*p & 0xE0) == 0xC0 && isCont((char)p[1]))  { c = ((*p & 0x1Fu) << 6) | (p[1] & 0x3F); len = 2; }
        else if ((*p & 0xF0) == 0xE0 && isCont((char)p[1]) && isCont((char)p[2]))
            { c = ((*p & 0x0Fu) << 12) | ((p[1] & 0x3Fu) << 6) | (p[2] & 0x3F); len = 3; }
        else { c = 0; len = 1; while (isCont((char)p[len])) len++; }
        const char b = baseLetter(c);
        out[k++] = b ? b : '?';
        p += len;
    }
    out[k] = 0;
    return k;
}
// Code points in [s].
inline size_t chars(const char* s) {
    size_t n = 0;
    for (; s && *s; s++) if (!isCont(*s)) n++;
    return n;
}

inline void upper(char* s) { mapCase(s, true); }
// Sentence case: first character kept, the rest lowered.
inline void sentence(char* s) { mapCase(s, false, true); }

}  // namespace Utf8

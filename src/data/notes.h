#pragma once
// Ghi chú's notes (P-2026-11-29.35): the agents' last messages, one file per project, /notes/<project>.txt on
// LittleFS — "@<epoch>\n" then entries "Agent · project · HH:MM\n<message>\n\n", newest first, ≤ 4 KB a file,
// ≤ 8 files (the oldest goes). Written by /hook on a Stop with a message; read in streams (never whole in RAM).
#include <stdint.h>
#include <stddef.h>

namespace Notes {

constexpr int kMaxFiles = 8;
constexpr size_t kMaxBytes = 4096;

struct Info { char name[24]; uint32_t at; };   // name without ".txt"; at = epoch written (0 = clock not set)

// A message of [agent] in [project] (newest on top).
void add(const char* agent, const char* project, const char* message);
// The notes, newest first; returns how many (≤ max).
int list(Info* out, int max);
// Lines [from, from + n) of note [name] wrapped at 30 characters: emit(i, s, len) for each; returns the total.
// [count] false: stop after line from + n − 1 (a repaint that needs only the lines shown) — returns from + n then.
typedef void (*LineFn)(int i, const char* s, int len, void* ctx);
int lines(const char* name, int from, int n, LineFn fn, void* ctx, bool count = true);

}  // namespace Notes

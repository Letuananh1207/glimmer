#pragma once
// Windows Media Player's link to the app (P-2026-11-29.46; protocol in media_core.h). Plain HTTP to the photo source
// (Photos::source(): the app's library server), one kept-alive connection on the heap while a video plays.
#include <stdint.h>
#include <stddef.h>
#include "media_core.h"

namespace MediaNet {

bool ready();                                   // the app told us where it is (POST /api/photos/source)
bool list(MediaCore::State& s);                 // false = the app did not answer (3 s)
// A command (media_core.h): [id] / [pos] / [v] / [on] < 0 = not sent. False = the app did not answer.
bool cmd(const char* what, int id = -1, int32_t pos = -1, int v = -1, int on = -1);
// The frame of now: 1 = a JPEG in [buf] ([len] B, malloc'd — the caller frees it), 0 = no picture (buffering /
// stopped; [s] updated from the headers), −1 = the app did not answer / a bad frame.
// [peek] = only the state (`?peek=1`: the phone answers 204 + the headers) — the heartbeat while nothing is drawn, so
// the phone knows the device still plays it (app R-VD-6).
int frame(MediaCore::State& s, uint8_t*& buf, size_t& len, bool peek = false);
void hangUp();                                  // the kept-alive connection goes (stopped / window closed)

}  // namespace MediaNet

#pragma once
// XP's Run box and the one-line edit box (P-2026-11-29.45, screen_specs §17 XP-Run; geometry in run_core.h /
// textfield_core.h). A box of the screen, like the About box: drawn by main.cpp over the desktop / the window on
// screen (after its draw(), under a menu), no taskbar button; the window under it waits (no tick()).
#include <stdint.h>
#include "run_core.h"

namespace XPRun {

// The whole box (+ its list, + the error box when it is up).
void draw(const RunCore::Box& b);
// Only the field's inside (text, selection, caret) — after a key / typed text.
void field(const RunCore::Box& b, bool caret);
// The list under the field (nothing when it is closed).
void list(const RunCore::Box& b);
// The caret blinking: only its 1×12 column repaints.
void caret(const RunCore::Box& b, bool on);
// OK (dim when the field is empty).
void okButton(const RunCore::Box& b);
// The error box alone (over the Run box).
void error(const RunCore::Box& b);

// The edit box's inside at (ix, iy, iw × 16) — white, the text from [f.off] ([cols] letters), the selection
// (xpSelect, white text) or the caret 1×12. Shared with Kết quả tìm kiếm.
void textBox(int ix, int iy, int iw, const TextField::Field& f, int cols, bool caret);
// Only the caret's column of that box (blink).
void textCaret(int ix, int iy, int iw, const TextField::Field& f, int cols, bool on);

}  // namespace XPRun

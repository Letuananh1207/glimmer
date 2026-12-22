// Christmas on the Claude window (P-2026-12-22.48). Everything is a no-op out of season.
// Static decoration: whoever clears a band the lights / a hat reach into paints them again.
#pragma once
#include <stdint.h>

namespace Xmas {
    enum Hat : uint8_t { HAT_TYPING, HAT_AWAKE, HAT_ASLEEP, HAT_TITLE, HAT_TASKBAR };

    bool on();                                    // in season by the device's clock, once it is synced
    void lights(int x0 = 2, int x1 = 238);        // the part of the string in x0..x1-1 (y 22..28)
    void hat(Hat h, int dx = 0, int dy = 0);      // HAT_TASKBAR: dx = the button's x
}

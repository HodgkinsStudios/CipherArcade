#include "SpectarInput.h"

namespace board_spectar {

u8 SpectarInput::readIN0() const {
    u8 v = 0xff;
    // Spectar is an alternating-player cabinet with one board control port.
    // P1/P2 frontend mappings therefore feed the same physical joystick/fire lines.
    const bool right = state_.p1_right || state_.p2_right;
    const bool left  = state_.p1_left  || state_.p2_left;
    const bool up    = state_.p1_up    || state_.p2_up;
    const bool down  = state_.p1_down  || state_.p2_down;
    const bool fire  = state_.p1_fire  || state_.p2_fire;
    if (state_.start1) v &= ~0x01;
    if (state_.start2) v &= ~0x02;
    if (right) v &= ~0x04;
    if (left)  v &= ~0x08;
    if (fire)  v &= ~0x10;
    if (up)    v &= ~0x20;
    if (down)  v &= ~0x40;
    if (state_.coin1) v &= ~0x80;
    return v;
}

u8 SpectarInput::readDSW() const {
    // MAME's Spectar/Targ defaults: quarters, 1C/1C, 3 lives, top-score credit.
    // Coin 2 shares bit 0 and is active low.
    u8 v = 0xc9;
    if (state_.coin2) v &= ~0x01;
    return v;
}

} // namespace board_spectar

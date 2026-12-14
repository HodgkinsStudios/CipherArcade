#include "TetrisInput.h"
#include <cstring>

namespace board_tetris {

TetrisInput::TetrisInput() { reset(); }
void TetrisInput::reset() { std::memset(&state_, 0, sizeof(state_)); }
void TetrisInput::releaseMomentaryInputs() {
    std::memset(&state_, 0, sizeof(state_));
}

u8 TetrisInput::readIN0(bool vblank) const {
    u8 v = 0x00; // inputs are active-high except the VBLANK sense line
    if (state_.coin2) v |= 0x01;
    if (state_.coin1) v |= 0x02;
    // Atari service DIPs. The inherited frontend exposes F1 as a toggle
    // and F3 as a momentary maintenance switch, so no extra UI is needed.
    if (state_.rack_advance) v |= 0x04;       // Freeze
    if (state_.cocktail_cabinet) v |= 0x08;  // Freeze Step
    // bits 4/5 unused.
    if (!vblank) v |= 0x40; // IP_ACTIVE_LOW VBLANK input
    if (state_.service_test || state_.service1) v |= 0x80;
    return v;
}

u8 TetrisInput::readIN1() const {
    u8 v = 0x00;
    // The original board ties each player's Start and Action/Rotate together.
    // Keep 1/2 as the authentic line and accept Up/W as a frontend convenience.
    if (state_.start1 || state_.p1_up) v |= 0x01;
    if (state_.p1_down)  v |= 0x02;
    if (state_.p1_right) v |= 0x04;
    if (state_.p1_left)  v |= 0x08;
    if (state_.start2 || state_.p2_up) v |= 0x10;
    if (state_.p2_down)  v |= 0x20;
    if (state_.p2_right) v |= 0x40;
    if (state_.p2_left)  v |= 0x80;
    return v;
}

} // namespace board_tetris

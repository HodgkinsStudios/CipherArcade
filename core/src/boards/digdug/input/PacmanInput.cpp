#include "PacmanInput.h"
#include <cstring>

namespace board_digdug {

PacmanInput::PacmanInput() { reset(); }

void PacmanInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    // Conservative original-board defaults: normal difficulty/continue/demo sound,
    // standard 1C/1C upright game. The custom 53XX exposes these two full bytes.
    dsw1_ = 0x99;
    dsw2_ = 0x24;
}

void PacmanInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cocktail;
}

u8 PacmanInput::readIN0() const {
    u8 v = 0xFF;
    if (state_.p1_up)    v &= ~0x01;
    if (state_.p1_right) v &= ~0x02;
    if (state_.p1_down)  v &= ~0x04;
    if (state_.p1_left)  v &= ~0x08;
    if (state_.p2_up)    v &= ~0x10;
    if (state_.p2_right) v &= ~0x20;
    if (state_.p2_down)  v &= ~0x40;
    if (state_.p2_left)  v &= ~0x80;
    return v;
}

u8 PacmanInput::readIN1() const {
    u8 v = 0xFF;
    if (state_.p1_button)    v &= ~0x01;
    if (state_.p2_button)    v &= ~0x02;
    if (state_.start1)       v &= ~0x04;
    if (state_.start2)       v &= ~0x08;
    if (state_.coin1)        v &= ~0x10;
    if (state_.coin2)        v &= ~0x20;
    if (state_.service1)     v &= ~0x40;
    if (state_.service_test) v &= ~0x80;
    return v;
}

PacmanInputStateSnapshot PacmanInput::captureState() const {
    PacmanInputStateSnapshot s; s.state = state_; s.dsw1 = dsw1_; s.dsw2 = dsw2_; return s;
}

void PacmanInput::restoreState(const PacmanInputStateSnapshot& s) {
    state_ = s.state; dsw1_ = s.dsw1; dsw2_ = s.dsw2;
}

} // namespace board_digdug

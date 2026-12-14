#include "PacmanInput.h"
#include <cstring>

namespace board_pengo {

PacmanInput::PacmanInput() { reset(); }

void PacmanInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    // Pengo defaults: 30,000 bonus, demo sounds on, upright, 3 lives,
    // rack test off, medium difficulty; Coin A/B both 1C/1C.
    dsw1_ = 0xB0;
    dsw2_ = 0xCC;
}

PacmanInputStateSnapshot PacmanInput::captureState() const {
    PacmanInputStateSnapshot s;
    s.state = state_;
    s.dsw1 = dsw1_;
    s.dsw2 = dsw2_;
    return s;
}

void PacmanInput::restoreState(const PacmanInputStateSnapshot& s) {
    state_ = s.state;
    dsw1_ = s.dsw1;
    dsw2_ = s.dsw2;
}

void PacmanInput::releaseMomentaryInputs() {
    const bool cabinet = state_.cocktail_cabinet;
    const bool rackAdvanceSwitch = state_.rack_advance;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cabinet;
    state_.rack_advance = rackAdvanceSwitch;
}

u8 PacmanInput::readIN0() const {
    u8 v = 0xFF;
    if (state_.p1_up)     v &= ~0x01;
    if (state_.p1_down)   v &= ~0x02;
    if (state_.p1_left)   v &= ~0x04;
    if (state_.p1_right)  v &= ~0x08;
    if (state_.coin1)     v &= ~0x10;
    if (state_.coin2)     v &= ~0x20;
    if (state_.coin3)     v &= ~0x40;
    if (state_.p1_action) v &= ~0x80;
    return v;
}

u8 PacmanInput::readIN1() const {
    u8 v = 0xFF;
    if (state_.p2_up)      v &= ~0x01;
    if (state_.p2_down)    v &= ~0x02;
    if (state_.p2_left)    v &= ~0x04;
    if (state_.p2_right)   v &= ~0x08;
    if (state_.service_test || state_.service1) v &= ~0x10;
    if (state_.start1)     v &= ~0x20;
    if (state_.start2)     v &= ~0x40;
    if (state_.p2_action)  v &= ~0x80;
    return v;
}

u8 PacmanInput::readDSW1() const {
    u8 v = dsw1_;
    if (state_.cocktail_cabinet) v |= 0x04; else v &= ~0x04;
    if (state_.rack_advance) v &= ~0x20; else v |= 0x20;
    return v;
}

} // namespace board_pengo

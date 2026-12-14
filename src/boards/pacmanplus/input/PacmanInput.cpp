#include "PacmanInput.h"
#include <cstring>

namespace pacplus_core {

PacmanInput::PacmanInput() { reset(); }

void PacmanInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    // 1C/1C, 3 lives, 10,000 bonus, normal difficulty, normal ghost names.
    dsw1_ = 0xC9;
    // DSW2 is physically unused on Pac-Man/Pac-Man Plus, but the board
    // definition treats those unused lines as active-high inputs. Their
    // inactive electrical level is therefore 0, not 0xFF.
    dsw2_ = 0x00;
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
    if (state_.p1_up)        v &= ~0x01;
    if (state_.p1_left)      v &= ~0x02;
    if (state_.p1_right)     v &= ~0x04;
    if (state_.p1_down)      v &= ~0x08;
    if (state_.rack_advance) v &= ~0x10;
    if (state_.coin1)        v &= ~0x20;
    if (state_.coin2)        v &= ~0x40;
    if (state_.service1)     v &= ~0x80;
    return v;
}

u8 PacmanInput::readIN1() const {
    u8 v = 0xFF;
    if (state_.p2_up)            v &= ~0x01;
    if (state_.p2_left)          v &= ~0x02;
    if (state_.p2_right)         v &= ~0x04;
    if (state_.p2_down)          v &= ~0x08;
    if (state_.service_test)     v &= ~0x10;
    if (state_.start1)           v &= ~0x20;
    if (state_.start2)           v &= ~0x40;
    if (state_.cocktail_cabinet) v &= ~0x80;
    return v;
}

} // namespace pacplus_core

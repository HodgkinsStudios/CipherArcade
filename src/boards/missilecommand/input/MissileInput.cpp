#include "MissileInput.h"
#include <cstring>

namespace board_missilecommand {

MissileInput::MissileInput() { reset(); }

void MissileInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    // User-friendly original-cabinet defaults: 1C/1C, English; 6 cities, mini trackball,
    // bonus city at 10,000, upright cabinet.
    r10_ = 0x80;
    r8_ = 0x73;
    p1x_ = p1y_ = p2x_ = p2y_ = 0;
    p1_hdir_ = p1_vdir_ = p2_hdir_ = p2_vdir_ = false;
}

void MissileInput::releaseMomentaryInputs() {
    const bool serviceTest = state_.service_test;
    std::memset(&state_, 0, sizeof(state_));
    state_.service_test = serviceTest;
}

u8 MissileInput::readIN0() const {
    u8 v = 0xff;
    if (state_.p2_fire_right)  v &= ~0x01;
    if (state_.p2_fire_center) v &= ~0x02;
    if (state_.p2_fire_left)   v &= ~0x04;
    if (state_.start2)         v &= ~0x08;
    if (state_.start1)         v &= ~0x10;
    if (state_.coin1)          v &= ~0x20;
    if (state_.coin2)          v &= ~0x40;
    if (state_.coin3)          v &= ~0x80;
    return v;
}

u8 MissileInput::readIN1(bool vblank, bool hdir, bool vdir) const {
    u8 v = 0x00;
    if (!state_.p1_fire_right)  v |= 0x01;
    if (!state_.p1_fire_center) v |= 0x02;
    if (!state_.p1_fire_left)   v |= 0x04;
    if (vdir)                    v |= 0x08;
    if (hdir)                    v |= 0x10;
    if (!state_.tilt)            v |= 0x20;
    if (!state_.service_test)    v |= 0x40;
    if (vblank)                  v |= 0x80;
    return v;
}

u8 MissileInput::trackX(bool cocktail) const { return cocktail ? (p2x_ & 0x0f) : (p1x_ & 0x0f); }
u8 MissileInput::trackY(bool cocktail) const { return cocktail ? (p2y_ & 0x0f) : (p1y_ & 0x0f); }

void MissileInput::advanceTrackballOneFrame() {
    auto moveAxis = [](bool neg, bool pos, u8& count, bool& dir) {
        // A keyboard-held direction advances several quadrature counts/frame.
        // The game reads only a wrapping 4-bit counter, matching the hardware.
        const int delta = (pos ? 3 : 0) - (neg ? 3 : 0);
        if (!delta) return;
        dir = delta < 0;
        count = static_cast<u8>((count + delta) & 0x0f);
    };
    moveAxis(state_.p1_left, state_.p1_right, p1x_, p1_hdir_);
    // Original upright Y trackball port is reversed relative to screen Y.
    moveAxis(state_.p1_down, state_.p1_up, p1y_, p1_vdir_);
    moveAxis(state_.p2_right, state_.p2_left, p2x_, p2_hdir_);
    moveAxis(state_.p2_down, state_.p2_up, p2y_, p2_vdir_);
}

} // namespace board_missilecommand

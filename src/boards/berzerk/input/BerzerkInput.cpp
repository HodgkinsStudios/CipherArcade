#include "BerzerkInput.h"
#include <cstring>

namespace board_berzerk {

BerzerkInput::BerzerkInput() { reset(); }

void BerzerkInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    // MAME/manual-compatible Berzerk defaults: game mode, English, 1C/1C,
    // bonus lives at 5000 and 10000. Unused active-low bits read high.
    f2_ = 0xfc; // bits 2-5 unused high, bonus=0xc0, tests off
    f3_ = 0x3c; // bits 2-5 unused high, language English, tests off
    f4_ = 0xf0; // coin chute 1 = 1C/1C
    f5_ = 0xf0; // coin chute 2 = 1C/1C
    f6_ = 0xf0; // coin chute 3 = 1C/1C
    state_.cocktail_cabinet = false;
}

void BerzerkInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cocktail;
}

u8 BerzerkInput::readP1() const {
    u8 v = 0xff;
    if (state_.p1_left)  v &= ~0x01;
    if (state_.p1_right) v &= ~0x02;
    if (state_.p1_up)    v &= ~0x04;
    if (state_.p1_down)  v &= ~0x08;
    if (state_.p1_fire)  v &= ~0x10;
    return v;
}

u8 BerzerkInput::readP2() const {
    u8 v = 0x7f;
    if (!state_.cocktail_cabinet) v |= 0x80; // upright cabinet default
    if (state_.p2_left)  v &= ~0x01;
    if (state_.p2_right) v &= ~0x02;
    if (state_.p2_up)    v &= ~0x04;
    if (state_.p2_down)  v &= ~0x08;
    if (state_.p2_fire)  v &= ~0x10;
    return v;
}

u8 BerzerkInput::readSystem() const {
    u8 v = 0xff;
    if (state_.start1) v &= ~0x01;
    if (state_.start2) v &= ~0x02;
    if (state_.coin3)  v &= ~0x20;
    if (state_.coin2)  v &= ~0x40;
    if (state_.coin1)  v &= ~0x80;
    return v;
}

u8 BerzerkInput::readSW2() const {
    // Bit 0 and bit 7 are active-high service/bookkeeping switches. Bits 1-6
    // are active-low unused and therefore normally high.
    u8 v = 0x7e;
    if (state_.service1) v |= 0x01;
    if (state_.service2) v |= 0x80;
    return v;
}

} // namespace board_berzerk

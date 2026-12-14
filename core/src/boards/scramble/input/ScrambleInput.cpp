#include "ScrambleInput.h"

namespace board_scramble {

void ScrambleInput::reset() {
    state_ = InputState();
}

void ScrambleInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    state_ = InputState();
    state_.cocktail_cabinet = cocktail;
}

u8 ScrambleInput::readIN0() const {
    // Active-low Konami Scramble IN0.
    u8 v = 0xff;
    if (state_.p2_up)   v &= ~0x01;
    if (state_.p1_bomb) v &= ~0x02;
    if (state_.service1)v &= ~0x04;
    if (state_.p1_fire) v &= ~0x08;
    if (state_.p1_right)v &= ~0x10;
    if (state_.p1_left) v &= ~0x20;
    if (state_.coin2)   v &= ~0x40;
    if (state_.coin1)   v &= ~0x80;
    return v;
}

u8 ScrambleInput::readIN1() const {
    // Bits 0-1: lives DIP, default 00 = 3 lives. Remaining controls active-low.
    u8 v = 0xfc;
    if (state_.p2_bomb) v &= ~0x04;
    if (state_.p2_fire) v &= ~0x08;
    if (state_.p2_right)v &= ~0x10;
    if (state_.p2_left) v &= ~0x20;
    if (state_.start2)  v &= ~0x40;
    if (state_.start1)  v &= ~0x80;
    return v;
}

u8 ScrambleInput::readIN2(bool protectionBit) const {
    // Current parent Scramble input definition. Bits 5 and 7 are two
    // active-low custom lines driven from the upper bit of the 6J protection
    // result. With protectionBit=0 they idle high; with it asserted both
    // physical input bits are pulled low.
    u8 v = 0xf1;
    if (protectionBit) v &= static_cast<u8>(~0xa0);
    if (state_.p2_down) v &= ~0x01;
    if (state_.p1_up)   v &= ~0x10;
    if (state_.p1_down) v &= ~0x40;
    if (state_.cocktail_cabinet) v |= 0x08;
    return v;
}

} // namespace board_scramble

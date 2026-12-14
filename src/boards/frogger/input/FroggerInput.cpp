#include "FroggerInput.h"
#include <cstring>

namespace board_frogger {

FroggerInput::FroggerInput() { reset(); }

void FroggerInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    lives_bits_ = 0x00;   // 3 lives
    coinage_bits_ = 0x00; // A/B/C 1C/1C
}

void FroggerInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cocktail;
}

u8 FroggerInput::readIN0() const {
    u8 v = 0xff;
    if (state_.p2_up)    v &= static_cast<u8>(~0x01u); // cocktail joystick up
    if (state_.service1) v &= static_cast<u8>(~0x04u);
    if (state_.p1_right) v &= static_cast<u8>(~0x10u);
    if (state_.p1_left)  v &= static_cast<u8>(~0x20u);
    if (state_.coin2)    v &= static_cast<u8>(~0x40u);
    if (state_.coin1)    v &= static_cast<u8>(~0x80u);
    return v;
}

u8 FroggerInput::readIN1() const {
    u8 v = static_cast<u8>(0xffu);
    v = static_cast<u8>((v & ~0x03u) | lives_bits_);
    if (state_.p2_right) v &= static_cast<u8>(~0x10u);
    if (state_.p2_left)  v &= static_cast<u8>(~0x20u);
    if (state_.start2)   v &= static_cast<u8>(~0x40u);
    if (state_.start1)   v &= static_cast<u8>(~0x80u);
    return v;
}

u8 FroggerInput::readIN2() const {
    u8 v = 0xff;
    v = static_cast<u8>((v & ~0x06u) | coinage_bits_);
    if (!state_.cocktail_cabinet) v &= static_cast<u8>(~0x08u); // upright = active-low DIP 0
    if (state_.p1_up)   v &= static_cast<u8>(~0x10u);
    if (state_.p2_down) v &= static_cast<u8>(~0x01u);
    if (state_.p1_down) v &= static_cast<u8>(~0x40u);
    return v;
}

} // namespace board_frogger

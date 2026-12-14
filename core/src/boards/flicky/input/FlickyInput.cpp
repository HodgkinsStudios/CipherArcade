#include "FlickyInput.h"
#include <cstring>
namespace board_flicky {
FlickyInput::FlickyInput() { reset(); }
void FlickyInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    swa_ = 0xff; // Coin A/B: 1 coin / 1 credit
    // Upright, unused SW2 on, 3 lives, 30k/80k/160k bonus, easy, SW0 read at $0D.
    swb_ = 0xfe;
}
void FlickyInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cocktail;
}
u8 FlickyInput::readP1() const {
    u8 v = 0xff;
    if (state_.p1_button1) v &= ~0x04;
    if (state_.p1_right)   v &= ~0x40;
    if (state_.p1_left)    v &= ~0x80;
    return v;
}
u8 FlickyInput::readP2() const {
    u8 v = 0xff;
    if (state_.p2_button1) v &= ~0x04;
    if (state_.p2_right)   v &= ~0x40;
    if (state_.p2_left)    v &= ~0x80;
    return v;
}
u8 FlickyInput::readSystem() const {
    u8 v = 0xff;
    if (state_.coin1)        v &= ~0x01;
    if (state_.coin2)        v &= ~0x02;
    if (state_.service_test) v &= ~0x04;
    if (state_.service1)     v &= ~0x08;
    if (state_.start1)       v &= ~0x10;
    if (state_.start2)       v &= ~0x20;
    return v;
}
}

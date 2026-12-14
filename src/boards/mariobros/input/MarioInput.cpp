#include "MarioInput.h"
#include <cstring>
namespace board_mariobros {
MarioInput::MarioInput() { reset(); }
void MarioInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    dsw_ = 0x00; // 3 lives, 1C/1C, revision-F 20k/40k/20k+, Easy
}
void MarioInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cocktail;
}
u8 MarioInput::readIN0() const {
    u8 v = 0;
    if (state_.p1_right) v |= 0x01;
    if (state_.p1_left)  v |= 0x02;
    if (state_.p1_up)    v |= 0x10; // frontend's Up mapping is Mario's JUMP button
    if (state_.start1)   v |= 0x20;
    if (state_.start2)   v |= 0x40;
    if (state_.service1 || state_.service_test) v |= 0x80;
    return v;
}
u8 MarioInput::readIN1() const {
    u8 v = 0;
    if (state_.p2_right) v |= 0x01;
    if (state_.p2_left)  v |= 0x02;
    if (state_.p2_up)    v |= 0x10; // frontend's Up mapping is Luigi's JUMP button
    if (state_.coin1)    v |= 0x20;
    if (state_.coin2)    v |= 0x40;
    return v;
}
}

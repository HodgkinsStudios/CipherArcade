#include "BubbleInput.h"
#include <cstring>
namespace board_bubblebobble {
BubbleInput::BubbleInput() { reset(); }
void BubbleInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    // MAME defaults for the original protected World set:
    // English, normal screen, demo sounds on, 1C/1C; Normal, 30k/100k/400k, 3 lives, 512kb ROM type.
    dsw1_ = 0xFE;
    dsw2_ = 0xFF;
}
void BubbleInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cocktail;
}
u8 BubbleInput::readIN0() const {
    // Original protected board: tilt/service and MCU control readbacks are active-low;
    // coin inputs are active-high. Idle therefore reads F3, not 00.
    u8 v = 0xF3;
    if (state_.service_test) v &= ~0x01; // tilt/test helper
    if (state_.service1) v &= ~0x02;
    if (state_.coin1) v |= 0x04;
    if (state_.coin2) v |= 0x08;
    return v;
}
static u8 playerPort(bool left, bool right, bool jump, bool bubble, bool start) {
    u8 v = 0xFF;
    if (left)   v &= ~0x01;
    if (right)  v &= ~0x02;
    if (jump)   v &= ~0x10; // BUTTON2
    if (bubble) v &= ~0x20; // BUTTON1
    if (start)  v &= ~0x40;
    return v;
}
u8 BubbleInput::readP1() const { return playerPort(state_.p1_left,state_.p1_right,state_.p1_up,state_.p1_down,state_.start1); }
u8 BubbleInput::readP2() const { return playerPort(state_.p2_left,state_.p2_right,state_.p2_up,state_.p2_down,state_.start2); }
}

#include "MrDoInput.h"

namespace board_mrdo {

InputState::InputState()
    : p1_left(false), p1_down(false), p1_right(false), p1_up(false), p1_fire(false),
      p2_left(false), p2_down(false), p2_right(false), p2_up(false), p2_fire(false),
      start1(false), start2(false), coin1(false), coin2(false), tilt(false) {}

MrDoInput::MrDoInput() { reset(); }

void MrDoInput::reset() {
    state_ = InputState();
    // Canonical MAME defaults: Easy difficulty/special/extra, upright, 3 lives,
    // and 1 coin / 1 credit for both coin slots.
    dsw1_ = 0xDF;
    dsw2_ = 0xFF;
}

u8 MrDoInput::readP1() const {
    u8 v = 0xFF;
    if (state_.p1_left)  v &= ~0x01;
    if (state_.p1_down)  v &= ~0x02;
    if (state_.p1_right) v &= ~0x04;
    if (state_.p1_up)    v &= ~0x08;
    if (state_.p1_fire)  v &= ~0x10;
    if (state_.start1)   v &= ~0x20;
    if (state_.start2)   v &= ~0x40;
    if (state_.tilt)     v &= ~0x80;
    return v;
}

u8 MrDoInput::readP2() const {
    u8 v = 0xFF;
    if (state_.p2_left)  v &= ~0x01;
    if (state_.p2_down)  v &= ~0x02;
    if (state_.p2_right) v &= ~0x04;
    if (state_.p2_up)    v &= ~0x08;
    if (state_.p2_fire)  v &= ~0x10;
    if (state_.coin1)    v &= ~0x40;
    if (state_.coin2)    v &= ~0x80;
    return v;
}

} // namespace board_mrdo

#include "DonkeyKongInput.h"
namespace board_donkeykong {
InputState::InputState()
: p1_up(false), p1_down(false), p1_left(false), p1_right(false), p1_jump(false),
  p2_up(false), p2_down(false), p2_left(false), p2_right(false), p2_jump(false),
  coin1(false), coin2(false), start1(false), start2(false), service1(false), service_test(false) {}
DonkeyKongInput::DonkeyKongInput() : dsw_(0x80) { reset(); }
void DonkeyKongInput::reset() { state_ = InputState(); dsw_ = 0x80; }
u8 DonkeyKongInput::readIN0() const {
    u8 v = 0;
    if (state_.p1_right) v |= 0x01;
    if (state_.p1_left)  v |= 0x02;
    if (state_.p1_up)    v |= 0x04;
    if (state_.p1_down)  v |= 0x08;
    if (state_.p1_jump)  v |= 0x10;
    return v;
}
u8 DonkeyKongInput::readIN1() const {
    u8 v = 0;
    if (state_.p2_right) v |= 0x01;
    if (state_.p2_left)  v |= 0x02;
    if (state_.p2_up)    v |= 0x04;
    if (state_.p2_down)  v |= 0x08;
    if (state_.p2_jump)  v |= 0x10;
    return v;
}
u8 DonkeyKongInput::readIN2() const {
    u8 v = 0;
    if (state_.service_test) v |= 0x01;
    if (state_.start1) v |= 0x04;
    if (state_.start2) v |= 0x08;
    if (state_.coin1 || state_.coin2 || state_.service1) v |= 0x80;
    return v;
}
} // namespace board_donkeykong

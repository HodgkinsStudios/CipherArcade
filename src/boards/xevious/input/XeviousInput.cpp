// Created by Jacob Hodgkins
#include "XeviousInput.h"

namespace board_xevious {

void XeviousInput::reset() {
    state_ = InputState();
    // These are also the factory-default Xevious DIP settings.
    dswa_ = 0xff;
    dswb_ = 0xff;
}

void XeviousInput::releaseMomentaryInputs() {
    state_ = InputState();
}

u8 XeviousInput::readIN0() const {
    u8 value = 0xff;
    if (state_.p1_up)    value &= ~0x01;
    if (state_.p1_right) value &= ~0x02;
    if (state_.p1_down)  value &= ~0x04;
    if (state_.p1_left)  value &= ~0x08;
    if (state_.p2_up)    value &= ~0x10;
    if (state_.p2_right) value &= ~0x20;
    if (state_.p2_down)  value &= ~0x40;
    if (state_.p2_left)  value &= ~0x80;
    return value;
}

u8 XeviousInput::readIN1() const {
    u8 value = 0xff;
    if (state_.p1_fire)      value &= ~0x01;
    if (state_.p2_fire)      value &= ~0x02;
    if (state_.start1)       value &= ~0x04;
    if (state_.start2)       value &= ~0x08;
    if (state_.coin1)        value &= ~0x10;
    if (state_.coin2)        value &= ~0x20;
    if (state_.service1)     value &= ~0x40;
    if (state_.service_test) value &= ~0x80;
    return value;
}

u8 XeviousInput::readDSWB() const {
    u8 value = dswb_;
    // Xevious physically multiplexes the second action button onto DSWB.
    if (state_.p1_bomb) value &= ~0x01;
    if (state_.p2_bomb) value &= ~0x10;
    return value;
}

} // namespace board_xevious

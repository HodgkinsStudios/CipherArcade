// Created by Jacob Hodgkins

#include "QBertInput.h"
#include <cstring>

namespace board_qbert {

QBertInput::QBertInput() { reset(); }

void QBertInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    // Demo sounds on, physical kicker enabled, upright cabinet, demo mode off,
    // normal credit mode. Unused switches are off.
    dsw_ = 0x02;
}

void QBertInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cocktail;
}

u8 QBertInput::readDSW() const {
    u8 v = dsw_;
    if (state_.cocktail_cabinet) v |= 0x04;
    else v &= static_cast<u8>(~0x04);
    return v;
}

u8 QBertInput::readIN1() const {
    // Q*bert's main I/O is active high except service/test on IP16.
    u8 v = 0x40; // IP16 is active-low service; inactive reads 1.
    if (state_.start1) v |= 0x01;
    if (state_.start2) v |= 0x02;
    if (state_.coin1)  v |= 0x04;
    if (state_.coin2)  v |= 0x08;
    if (state_.service_test) v &= static_cast<u8>(~0x40);
    if (state_.service1) v |= 0x80;
    return v;
}

u8 QBertInput::readIN4() const {
    u8 v = 0;
    if (state_.p1_right) v |= 0x01; // cabinet Down-Right
    if (state_.p1_left)  v |= 0x02; // cabinet Up-Left
    if (state_.p1_up)    v |= 0x04; // cabinet Up-Right
    if (state_.p1_down)  v |= 0x08; // cabinet Down-Left
    if (state_.p2_right) v |= 0x10;
    if (state_.p2_left)  v |= 0x20;
    if (state_.p2_up)    v |= 0x40;
    if (state_.p2_down)  v |= 0x80;
    return v;
}

} // namespace board_qbert

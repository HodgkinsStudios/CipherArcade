// Created by Jacob Hodgkins.
#include "GalaxianInput.h"
#include <cstring>

namespace board_galaxian {

GalaxianInput::GalaxianInput() { reset(); }

void GalaxianInput::reset() {
    std::memset(&state_, 0, sizeof(state_));
    // Original Galaxian defaults: upright, 1C/1C, 7000 bonus, 3 lives.
    coinage_bits_ = 0x00;
    bonus_bits_ = 0x00;
    three_lives_ = true;
}

void GalaxianInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    std::memset(&state_, 0, sizeof(state_));
    state_.cocktail_cabinet = cocktail;
}

u8 GalaxianInput::readIN0() const {
    u8 v = 0x00; // Galaxian's controls are active high.
    if (state_.coin1) v |= 0x01;
    if (state_.coin2) v |= 0x02;
    if (state_.p1_left) v |= 0x04;
    if (state_.p1_right) v |= 0x08;
    if (state_.p1_fire) v |= 0x10;
    if (state_.cocktail_cabinet) v |= 0x20;
    if (state_.service_test) v |= 0x40;
    if (state_.service1) v |= 0x80;
    return v;
}

u8 GalaxianInput::readIN1() const {
    u8 v = coinage_bits_;
    if (state_.start1) v |= 0x01;
    if (state_.start2) v |= 0x02;
    if (state_.p2_left) v |= 0x04;
    if (state_.p2_right) v |= 0x08;
    if (state_.p2_fire) v |= 0x10;
    return v;
}

u8 GalaxianInput::readIN2() const {
    u8 v = bonus_bits_;
    if (three_lives_) v |= 0x04;
    return v;
}

} // namespace board_galaxian

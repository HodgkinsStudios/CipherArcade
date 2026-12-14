#include "TapperInput.h"

namespace board_tapper {

TapperInput::TapperInput() : state_(), demo_sounds_(true), sound_dip_(0xff) {}

void TapperInput::reset() {
    // Cabinet/demo/sound DIP positions are physical settings and survive both
    // reset and power cycling. Only momentary/operator controls are released.
    releaseMomentaryInputs();
}

void TapperInput::releaseMomentaryInputs() {
    const bool cocktail = state_.cocktail_cabinet;
    state_ = InputState();
    state_.cocktail_cabinet = cocktail;
}

u8 TapperInput::readIP0() const {
    u8 value = 0xff;
    if (state_.coin1) value &= ~0x01;
    if (state_.coin2) value &= ~0x02;
    if (state_.start1) value &= ~0x04;
    if (state_.start2) value &= ~0x08;
    if (state_.tilt) value &= ~0x20;
    if (state_.service1) value &= ~0x40;
    if (state_.service_test) value &= ~0x80;
    return value;
}

u8 TapperInput::readIP1() const {
    u8 value = 0xff;
    if (state_.p1_right) value &= ~0x01;
    if (state_.p1_left) value &= ~0x02;
    if (state_.p1_down) value &= ~0x04;
    if (state_.p1_up) value &= ~0x08;
    if (state_.p1_button1) value &= ~0x10;
    return value;
}

u8 TapperInput::readIP2() const {
    u8 value = 0xff;
    if (state_.p2_right) value &= ~0x01;
    if (state_.p2_left) value &= ~0x02;
    if (state_.p2_down) value &= ~0x04;
    if (state_.p2_up) value &= ~0x08;
    if (state_.p2_button1) value &= ~0x10;
    return value;
}

u8 TapperInput::readIP3() const {
    // Tapper SSIO DIP bank: Demo Sounds is active-low, upright cabinet is
    // bit 6 high, and the one-coin-meter setting is bit 7 high.
    u8 value = 0xfb;
    if (!demo_sounds_) value |= 0x04;
    else value &= ~0x04;
    if (state_.cocktail_cabinet) value &= ~0x40;
    else value |= 0x40;
    return value;
}

void TapperInput::setDemoSounds(bool enabled) {
    demo_sounds_ = enabled;
}

} // namespace board_tapper

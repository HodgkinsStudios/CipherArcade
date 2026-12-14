#include "M62Input.h"
#include <cstring>

namespace board_kungfumaster {

M62Input::M62Input() { reset(); }

void M62Input::reset() {
    std::memset(&state_, 0, sizeof(state_));
    // Kung-Fu Master defaults: Easy, slow energy loss, 3 lives, 1C/1C;
    // upright cabinet, normal play, cheats/service off.
    dsw1_ = 0xff;
    dsw2_ = 0xfd;
    service_impulse_frames_ = 0;
    service_button_previous_ = false;
}

void M62Input::releaseMomentaryInputs() {
    std::memset(&state_, 0, sizeof(state_));
    service_impulse_frames_ = 0;
    service_button_previous_ = false;
}

void M62Input::beginFrame() {
    // The real/MAME input definition stretches a service-coin activation to
    // 19 video frames so even a quick key tap is reliably recognized.
    if (state_.service1 && !service_button_previous_) service_impulse_frames_ = 19;
    service_button_previous_ = state_.service1;
}

void M62Input::endFrame() {
    if (service_impulse_frames_ > 0) --service_impulse_frames_;
}

u8 M62Input::readSystem() const {
    u8 v = 0xff;
    if (state_.start1) v &= static_cast<u8>(~0x01);
    if (state_.start2) v &= static_cast<u8>(~0x02);
    if (service_impulse_frames_ > 0) v &= static_cast<u8>(~0x04);
    if (state_.coin1) v &= static_cast<u8>(~0x08);
    return v;
}

u8 M62Input::readP1() const {
    u8 v = 0xff;
    if (state_.p1_right)   v &= static_cast<u8>(~0x01);
    if (state_.p1_left)    v &= static_cast<u8>(~0x02);
    if (state_.p1_down)    v &= static_cast<u8>(~0x04);
    if (state_.p1_up)      v &= static_cast<u8>(~0x08);
    if (state_.p1_button2) v &= static_cast<u8>(~0x20);
    if (state_.p1_button1) v &= static_cast<u8>(~0x80);
    return v;
}

u8 M62Input::readP2() const {
    u8 v = 0xff;
    if (state_.p2_right)   v &= static_cast<u8>(~0x01);
    if (state_.p2_left)    v &= static_cast<u8>(~0x02);
    if (state_.p2_down)    v &= static_cast<u8>(~0x04);
    if (state_.p2_up)      v &= static_cast<u8>(~0x08);
    if (state_.coin2)      v &= static_cast<u8>(~0x10);
    if (state_.p2_button2) v &= static_cast<u8>(~0x20);
    if (state_.p2_button1) v &= static_cast<u8>(~0x80);
    return v;
}

u8 M62Input::readDSW2() const {
    // F2 presents the board's active-low service/test DIP without modifying
    // the stored DIP configuration.
    return state_.service_test ? static_cast<u8>(dsw2_ & ~0x80u) : dsw2_;
}

} // namespace board_kungfumaster

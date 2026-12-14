#pragma once
#include "../core/Types.h"
#include <cstring>

namespace board_dokidokipenguinland {

struct InputState {
    bool p1_up, p1_down, p1_left, p1_right;
    bool p1_button1, p1_button2;
    bool p2_up, p2_down, p2_left, p2_right;
    bool p2_button1, p2_button2;
    bool coin1, coin2, start1, start2;
    bool service1, service_test;
    bool rack_advance, cocktail_cabinet; // retained only for frontend compatibility
};

class DokiInput {
public:
    DokiInput() { reset(); }
    void reset() {
        std::memset(&state_, 0, sizeof(state_));
        // MAME default for Doki Doki Penguin Land: 1C/1C, attract sounds ON,
        // unused DIP 4 OFF. 8255 port C is active-low in the driver.
        dsw_ = 0xBF;
    }
    void releaseMomentaryInputs() {
        const bool cabinet = state_.cocktail_cabinet;
        std::memset(&state_, 0, sizeof(state_));
        state_.cocktail_cabinet = cabinet;
    }

    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readP1() const {
        u8 v = 0xff;
        if (state_.p1_up)      v &= ~0x01;
        if (state_.p1_down)    v &= ~0x02;
        if (state_.p1_left)    v &= ~0x04;
        if (state_.p1_right)   v &= ~0x08;
        if (state_.p1_button1) v &= ~0x10;
        if (state_.p1_button2) v &= ~0x20;
        if (state_.start1)     v &= ~0x40;
        if (state_.start2)     v &= ~0x80;
        return v;
    }

    u8 readP2() const {
        u8 v = 0xff;
        if (state_.p2_up)      v &= ~0x01;
        if (state_.p2_down)    v &= ~0x02;
        if (state_.p2_left)    v &= ~0x04;
        if (state_.p2_right)   v &= ~0x08;
        if (state_.p2_button1) v &= ~0x10;
        if (state_.p2_button2) v &= ~0x20;
        if (state_.service1 || state_.service_test) v &= ~0x40;
        if (state_.coin1 || state_.coin2)           v &= ~0x80;
        return v;
    }

    u8 readDSW() const { return dsw_; }
    void setDSW(u8 v) { dsw_ = v; }

private:
    InputState state_;
    u8 dsw_;
};

} // namespace board_dokidokipenguinland

// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <cstring>

namespace board_mappy {

struct InputState {
    bool p1_up, p1_down, p1_left, p1_right, p1_button;
    bool p2_up, p2_down, p2_left, p2_right, p2_button;
    bool coin1, coin2, start1, start2, service1, service_test, rack_advance, cocktail_cabinet;
};

struct MappyInputStateSnapshot {
    InputState state;
    u8 dsw1;
    u8 dsw2;
};

class MappyInput {
public:
    MappyInput() { reset(); }

    void reset() {
        std::memset(&state_, 0, sizeof(state_));
        dsw1_ = 0xff;
        dsw2_ = 0xff;
    }

    // Release transient control lines without disturbing operator configuration.
    void releaseMomentaryInputs() {
        const bool cocktail = state_.cocktail_cabinet;
        const bool serviceTest = state_.service_test;
        const bool rack = state_.rack_advance;
        std::memset(&state_, 0, sizeof(state_));
        state_.cocktail_cabinet = cocktail;
        state_.service_test = serviceTest;
        state_.rack_advance = rack;
    }

    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 p1() const {
        u8 v = 0x0f;
        // Mappy's gameplay is a 2-way horizontal joystick. Up/down remain
        // exposed to the frontend for parity/remapping but are not wired into
        // the original board's Mappy movement input.
        if (state_.p1_right) v &= ~0x02;
        if (state_.p1_left) v &= ~0x08;
        return v;
    }
    u8 p2() const {
        u8 v = 0x0f;
        if (state_.p2_right) v &= ~0x02;
        if (state_.p2_left) v &= ~0x08;
        return v;
    }
    u8 buttons() const {
        u8 v = 0x0f;
        if (state_.p1_button) v &= ~0x01;
        if (state_.p2_button) v &= ~0x02;
        if (state_.start1) v &= ~0x04;
        if (state_.start2) v &= ~0x08;
        return v;
    }
    u8 coins() const {
        u8 v = 0x0f;
        if (state_.coin1) v &= ~0x01;
        if (state_.coin2) v &= ~0x02;
        if (state_.service1) v &= ~0x08;
        return v;
    }
    u8 dsw0() const {
        u8 v = 0x0f;
        if (state_.cocktail_cabinet) v &= ~0x04;
        if (state_.service_test) v &= ~0x08;
        return v;
    }
    u8 dsw1() const {
        u8 v = dsw1_;
        if (state_.rack_advance) v &= ~0x40;
        return v;
    }
    u8 dsw2() const { return dsw2_; }

    void setDsw1(u8 v) { dsw1_ = v; }
    void setDsw2(u8 v) { dsw2_ = v; }
    // Alternate DSW spellings used by the expanded Mappy frontend.
    void setDSW1(u8 v) { setDsw1(v); }
    void setDSW2(u8 v) { setDsw2(v); }
    u8 readDSW1() const { return dsw1_; }
    u8 readDSW2() const { return dsw2_; }

    MappyInputStateSnapshot captureState() const {
        MappyInputStateSnapshot out;
        out.state = state_;
        out.dsw1 = dsw1_;
        out.dsw2 = dsw2_;
        return out;
    }
    void restoreState(const MappyInputStateSnapshot& in) {
        state_ = in.state;
        dsw1_ = in.dsw1;
        dsw2_ = in.dsw2;
    }

private:
    InputState state_;
    u8 dsw1_, dsw2_;
};

} // namespace board_mappy

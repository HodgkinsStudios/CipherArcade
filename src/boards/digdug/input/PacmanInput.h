#pragma once

#include "../core/Types.h"

namespace board_digdug {

struct InputState {
    bool p1_up, p1_down, p1_left, p1_right, p1_button;
    bool p2_up, p2_down, p2_left, p2_right, p2_button;
    bool coin1, coin2, start1, start2;
    bool service1, service_test;
    bool rack_advance;      // retained for frontend compatibility; unused by Dig Dug
    bool cocktail_cabinet; // physical cabinet configuration; unused by normal upright play
};

struct PacmanInputStateSnapshot {
    InputState state;
    u8 dsw1;
    u8 dsw2;
};

// Historical name retained because the frontend/common code already depends on it.
// The electrical layout implemented here is Dig Dug's IN0/IN1 + two DIP banks.
class PacmanInput {
public:
    PacmanInput();
    void reset();
    void releaseMomentaryInputs();

    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    // IN0 = upright/cocktail joysticks. IN1 = buttons/start/coins/service.
    u8 readIN0() const;
    u8 readIN1() const;
    u8 readDSW1() const { return dsw1_; }
    u8 readDSW2() const { return dsw2_; }

    void setDSW1(u8 value) { dsw1_ = value; }
    void setDSW2(u8 value) { dsw2_ = value; }

    PacmanInputStateSnapshot captureState() const;
    void restoreState(const PacmanInputStateSnapshot& state);

private:
    InputState state_;
    u8 dsw1_;
    u8 dsw2_;
};

} // namespace board_digdug

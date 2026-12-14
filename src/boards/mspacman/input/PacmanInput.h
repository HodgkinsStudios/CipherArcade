#pragma once

#include "../core/Types.h"

namespace board_mspacman {

struct InputState {
    bool p1_up;
    bool p1_down;
    bool p1_left;
    bool p1_right;
    bool p2_up;
    bool p2_down;
    bool p2_left;
    bool p2_right;
    bool coin1;
    bool coin2;
    bool start1;
    bool start2;
    bool service1;
    bool service_test;
    bool rack_advance;
    bool video_freeze; // physical SW8, hardware WAIT/freeze line (not ROM-readable DSW1)
    bool cocktail_cabinet;
};

struct PacmanInputStateSnapshot {
    InputState state;
    u8 dsw1;
    u8 dsw2;
};

class PacmanInput {
public:
    PacmanInput();
    void reset();                  // restore power-on/default configuration
    void releaseMomentaryInputs(); // preserve cabinet and physical DIP configuration

    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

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

} // namespace board_mspacman

#pragma once
#include "../core/Types.h"

namespace board_mrdo {

struct InputState {
    bool p1_left, p1_down, p1_right, p1_up, p1_fire;
    bool p2_left, p2_down, p2_right, p2_up, p2_fire;
    bool start1, start2, coin1, coin2, tilt;
    InputState();
};

class MrDoInput {
public:
    MrDoInput();
    void reset();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readP1() const;
    u8 readP2() const;
    u8 readDSW1() const { return dsw1_; }
    u8 readDSW2() const { return dsw2_; }
    // Compatibility aliases retained for frontend/debug-style code.
    u8 readIN0() const { return readP1(); }
    u8 readIN1() const { return readP2(); }

    void setDSW1(u8 value) { dsw1_ = value; }
    void setDSW2(u8 value) { dsw2_ = value; }

private:
    InputState state_;
    u8 dsw1_;
    u8 dsw2_;
};

} // namespace board_mrdo

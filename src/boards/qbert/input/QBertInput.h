#pragma once

// Created by Jacob Hodgkins

#include "../core/Types.h"

namespace board_qbert {

struct InputState {
    bool p1_up, p1_down, p1_left, p1_right;
    bool p2_up, p2_down, p2_left, p2_right;
    bool coin1, coin2, start1, start2;
    bool service1, service_test, rack_advance, cocktail_cabinet;
};

class QBertInput {
public:
    QBertInput();
    void reset();
    void releaseMomentaryInputs();

    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readDSW() const;
    u8 readIN1() const;
    u8 readIN2() const { return 0xff; }
    u8 readIN3() const { return 0xff; }
    u8 readIN4() const;

    void setDSW(u8 v) { dsw_ = v; }
    u8 dsw() const { return dsw_; }

private:
    InputState state_;
    u8 dsw_;
};

} // namespace board_qbert

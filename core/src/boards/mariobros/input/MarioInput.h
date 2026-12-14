#pragma once
#include "../core/Types.h"
namespace board_mariobros {
struct InputState {
    bool p1_up, p1_down, p1_left, p1_right;
    bool p2_up, p2_down, p2_left, p2_right;
    bool coin1, coin2, start1, start2;
    bool service1, service_test, rack_advance, cocktail_cabinet;
};
class MarioInput {
public:
    MarioInput();
    void reset();
    void releaseMomentaryInputs();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }
    u8 readIN0() const;
    u8 readIN1() const;
    u8 readDSW() const { return dsw_; }
    void setDSW(u8 value) { dsw_ = value; }
private:
    InputState state_;
    u8 dsw_;
};
}

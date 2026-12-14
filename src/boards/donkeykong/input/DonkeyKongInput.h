#pragma once
#include "../core/Types.h"
namespace board_donkeykong {
struct InputState {
    bool p1_up, p1_down, p1_left, p1_right, p1_jump;
    bool p2_up, p2_down, p2_left, p2_right, p2_jump;
    bool coin1, coin2, start1, start2;
    bool service1, service_test;
    InputState();
};
class DonkeyKongInput {
public:
    DonkeyKongInput();
    void reset();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }
    u8 readIN0() const;
    u8 readIN1() const;
    u8 readIN2() const;
    u8 readDSW() const { return dsw_; }
    void setDSW(u8 v) { dsw_ = v; }
private:
    InputState state_;
    u8 dsw_;
};
} // namespace board_donkeykong

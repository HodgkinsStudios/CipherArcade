#pragma once
#include "../core/Types.h"

namespace board_pacland {

// Kept layout-compatible with the Pac-Man frontend shell. For Pac-Land,
// p1_up/p2_up are the Jump buttons; p1_down/p2_down are intentionally unused.
struct InputState {
    bool p1_up, p1_down, p1_left, p1_right;
    bool p2_up, p2_down, p2_left, p2_right;
    bool coin1, coin2, start1, start2;
    bool service1, service_test, rack_advance, cocktail_cabinet;
};

class PaclandInput {
public:
    PaclandInput();
    void reset();
    void releaseMomentaryInputs();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 dswA() const { return dsw_a_; }
    u8 dswB() const { return dsw_b_; }
    void setDswA(u8 v) { dsw_a_ = v; }
    void setDswB(u8 v) { dsw_b_ = v; }

    u8 in0() const;
    u8 in1() const { return 0xff; }
    u8 in2() const;
    u8 multiplexed(unsigned offset) const;

private:
    InputState state_;
    u8 dsw_a_, dsw_b_;
};

} // namespace board_pacland

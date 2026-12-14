#pragma once
#include "../core/Types.h"

namespace board_frogger {

struct InputState {
    bool p1_up, p1_down, p1_left, p1_right;
    bool p2_up, p2_down, p2_left, p2_right;
    bool coin1, coin2, start1, start2;
    bool service1, service_test, rack_advance, cocktail_cabinet;
};

class FroggerInput {
public:
    FroggerInput();
    void reset();
    void releaseMomentaryInputs();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readIN0() const;
    u8 readIN1() const;
    u8 readIN2() const;
    u8 readIN3() const { return 0x00; }

    void setLivesBits(u8 bits) { lives_bits_ = bits & 0x03; }
    void setCoinageBits(u8 bits) { coinage_bits_ = bits & 0x06; }
    u8 livesBits() const { return lives_bits_; }
    u8 coinageBits() const { return coinage_bits_; }

private:
    InputState state_;
    u8 lives_bits_;
    u8 coinage_bits_;
};

} // namespace board_frogger

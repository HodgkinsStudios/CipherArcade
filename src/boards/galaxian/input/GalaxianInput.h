// Created by Jacob Hodgkins.
#pragma once
#include "../core/Types.h"

namespace board_galaxian {

struct InputState {
    bool p1_left;
    bool p1_right;
    bool p1_fire;
    bool p2_left;
    bool p2_right;
    bool p2_fire;
    bool coin1;
    bool coin2;
    bool start1;
    bool start2;
    bool service1;
    bool service_test;
    bool cocktail_cabinet;
};

class GalaxianInput {
public:
    GalaxianInput();
    void reset();
    void releaseMomentaryInputs();

    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readIN0() const;
    u8 readIN1() const;
    u8 readIN2() const;

    // Raw DIP portions, for future UI/debug expansion.
    void setCoinageBits(u8 bits) { coinage_bits_ = static_cast<u8>(bits & 0xC0); }
    void setBonusBits(u8 bits) { bonus_bits_ = static_cast<u8>(bits & 0x03); }
    void setLivesThree(bool three) { three_lives_ = three; }

private:
    InputState state_;
    u8 coinage_bits_;
    u8 bonus_bits_;
    bool three_lives_;
};

} // namespace board_galaxian

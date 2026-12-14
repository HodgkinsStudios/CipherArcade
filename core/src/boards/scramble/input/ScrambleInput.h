#pragma once
#include "../core/Types.h"

namespace board_scramble {

struct InputState {
    bool p1_up=false, p1_down=false, p1_left=false, p1_right=false;
    bool p1_fire=false, p1_bomb=false;
    bool p2_up=false, p2_down=false, p2_left=false, p2_right=false;
    bool p2_fire=false, p2_bomb=false;
    bool coin1=false, coin2=false, start1=false, start2=false;
    bool service1=false, service_test=false, rack_advance=false;
    bool cocktail_cabinet=false;
};

class ScrambleInput {
public:
    ScrambleInput() { reset(); }
    void reset();
    void releaseMomentaryInputs();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }
    u8 readIN0() const;
    u8 readIN1() const;
    u8 readIN2(bool protectionBit) const;
private:
    InputState state_;
};

} // namespace board_scramble

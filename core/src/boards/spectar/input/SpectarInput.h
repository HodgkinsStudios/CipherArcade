#pragma once
#include "../core/Types.h"

namespace board_spectar {

struct InputState {
    bool p1_up=false, p1_down=false, p1_left=false, p1_right=false, p1_fire=false;
    bool p2_up=false, p2_down=false, p2_left=false, p2_right=false, p2_fire=false;
    bool coin1=false, coin2=false, start1=false, start2=false;
};

class SpectarInput {
public:
    SpectarInput() { reset(); }
    void reset() { state_ = InputState(); }
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readIN0() const;
    u8 readDSW() const;

private:
    InputState state_;
};

} // namespace board_spectar

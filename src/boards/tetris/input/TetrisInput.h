#pragma once
#include "../core/Types.h"

namespace board_tetris {

// Kept field-for-field compatible with the Pac-Man frontend so the complete
// keyboard/gamepad mapping UI can be reused. Atari Tetris has no physical Up
// switch; Up is intentionally accepted as a convenience alias for Rotate.
struct InputState {
    bool p1_up, p1_down, p1_left, p1_right;
    bool p2_up, p2_down, p2_left, p2_right;
    bool coin1, coin2, start1, start2;
    bool service1, service_test, rack_advance, cocktail_cabinet;
};

class TetrisInput {
public:
    TetrisInput();
    void reset();
    void releaseMomentaryInputs();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readIN0(bool vblank) const;
    u8 readIN1() const;

private:
    InputState state_;
};

} // namespace board_tetris

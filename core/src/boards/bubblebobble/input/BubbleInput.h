#pragma once
#include "../core/Types.h"
namespace board_bubblebobble {
struct InputState {
    // To keep the original frontend API/layout intact, Up/Down are repurposed
    // as Bubble Bobble's two action buttons. Left/Right remain joystick inputs.
    bool p1_up, p1_down, p1_left, p1_right;
    bool p2_up, p2_down, p2_left, p2_right;
    bool coin1, coin2, start1, start2;
    bool service1, service_test, rack_advance, cocktail_cabinet;
};
class BubbleInput {
public:
    BubbleInput();
    void reset();
    void releaseMomentaryInputs();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }
    // Bubble Bobble MCU-visible ports.
    u8 readIN0() const; // coin/service, active high
    u8 readP1() const;  // controls, active low
    u8 readP2() const;
    u8 readDSW1() const { return dsw1_; }
    u8 readDSW2() const { return dsw2_; }
    // Kept for the old frontend/debug-facing shape.
    u8 readIN1() const { return readP1(); }
    void setDSW1(u8 v) { dsw1_ = v; }
    void setDSW2(u8 v) { dsw2_ = v; }
private:
    InputState state_;
    u8 dsw1_, dsw2_;
};
}

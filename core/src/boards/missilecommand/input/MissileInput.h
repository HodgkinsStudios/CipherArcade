#pragma once

#include "../core/Types.h"

namespace board_missilecommand {

struct InputState {
    bool p1_up, p1_down, p1_left, p1_right;
    bool p2_up, p2_down, p2_left, p2_right;
    bool p1_fire_left, p1_fire_center, p1_fire_right;
    bool p2_fire_left, p2_fire_center, p2_fire_right;
    bool coin1, coin2, coin3;
    bool start1, start2;
    bool service1, service_test, tilt;
};

class MissileInput {
public:
    MissileInput();
    void reset();
    void releaseMomentaryInputs();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readIN0() const;
    u8 readIN1(bool vblank, bool hdir, bool vdir) const;
    u8 readR10() const { return r10_; }
    u8 readR8() const { return r8_; }
    void setR10(u8 v) { r10_ = v; }
    void setR8(u8 v) { r8_ = v; }

    u8 trackX(bool cocktail) const;
    u8 trackY(bool cocktail) const;
    void advanceTrackballOneFrame();
    bool horizontalDirection(bool cocktail) const { return cocktail ? p2_hdir_ : p1_hdir_; }
    bool verticalDirection(bool cocktail) const { return cocktail ? p2_vdir_ : p1_vdir_; }

private:
    InputState state_;
    u8 r10_, r8_;
    u8 p1x_, p1y_, p2x_, p2y_;
    bool p1_hdir_, p1_vdir_, p2_hdir_, p2_vdir_;
};

} // namespace board_missilecommand

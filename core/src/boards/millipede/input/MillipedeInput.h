// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"

namespace board_millipede {

struct InputState {
    bool p1_up=false, p1_down=false, p1_left=false, p1_right=false, p1_fire=false;
    bool p2_up=false, p2_down=false, p2_left=false, p2_right=false, p2_fire=false;
    bool coin1=false, coin2=false, start1=false, start2=false;
    bool service1=false, service_test=false, tilt=false;
    // Kept for compatibility with the shared frontend input-state shape.
    bool rack_advance=false;
};

class MillipedeInput {
public:
    MillipedeInput();
    void reset();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    void advanceFrame();
    void advanceCycles(int cpuCycles, bool flipped);
    u8 readIN0(bool vblank, bool dswSelect, bool flipped);
    u8 readIN1(bool dswSelect, bool flipped);
    u8 readIN2(bool controlSelect) const;
    u8 readIN3() const;

    u8 dsw1() const { return dsw1_; }
    u8 dsw2() const { return dsw2_; }
    void setDsw1(u8 v) { dsw1_=v; }
    void setDsw2(u8 v) { dsw2_=v; }

private:
    u8 readTrackball(int idx, u8 switchBits, bool dswSelect);
    void moveTrackball(int idx, int delta);

    InputState state_;
    u8 track_[4];
    u8 old_[4];
    u8 sign_[4];
    u8 dsw1_, dsw2_;
    long long motion_phase_[4];
};

} // namespace board_millipede

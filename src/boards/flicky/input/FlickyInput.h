#pragma once
#include "../core/Types.h"

namespace board_flicky {
struct InputState {
    bool p1_button1, p1_left, p1_right;
    bool p2_button1, p2_left, p2_right;
    bool coin1, coin2, start1, start2;
    bool service1, service_test;
    bool cocktail_cabinet;
};

class FlickyInput {
public:
    FlickyInput();
    void reset();
    void releaseMomentaryInputs();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }
    u8 readP1() const;
    u8 readP2() const;
    u8 readSystem() const;
    u8 readSWA() const { return swa_; }
    u8 readSWB() const { return swb_; }
    void setSWA(u8 v) { swa_ = v; }
    void setSWB(u8 v) { swb_ = v; }
private:
    InputState state_;
    u8 swa_, swb_;
};
}

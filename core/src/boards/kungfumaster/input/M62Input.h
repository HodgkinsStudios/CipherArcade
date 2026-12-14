#pragma once
#include "../core/Types.h"
namespace board_kungfumaster {
struct InputState {
    bool p1_up, p1_down, p1_left, p1_right, p1_button1, p1_button2;
    bool p2_up, p2_down, p2_left, p2_right, p2_button1, p2_button2;
    bool coin1, coin2, start1, start2, service1, service_test;
    bool rack_advance, cocktail_cabinet; // retained for frontend compatibility; unused by M62
};
class M62Input {
public:
    M62Input();
    void reset();
    void releaseMomentaryInputs();
    void beginFrame();
    void endFrame();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }
    u8 readSystem() const;
    u8 readP1() const;
    u8 readP2() const;
    u8 readDSW1() const { return dsw1_; }
    u8 readDSW2() const;
    void setDSW1(u8 v) { dsw1_ = v; }
    void setDSW2(u8 v) { dsw2_ = v; }
private:
    InputState state_;
    u8 dsw1_, dsw2_;
    int service_impulse_frames_;
    bool service_button_previous_;
};
}

#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"

namespace board_burgertime {
struct InputState {
    bool p1_up=false,p1_down=false,p1_left=false,p1_right=false,p1_button1=false;
    bool p2_up=false,p2_down=false,p2_left=false,p2_right=false,p2_button1=false;
    bool coin1=false,coin2=false,start1=false,start2=false,tilt=false;
    // Kept so the reused frontend can clear its legacy service-key state harmlessly.
    bool service1=false,service_test=false,rack_advance=false;
};
class BurgerTimeInput {
public:
    InputState& state(){return state_;} const InputState& state() const{return state_;}
    void reset(){state_=InputState();}
    u8 p1() const;
    u8 p2() const;
    u8 system() const;
    u8 dsw1(bool vblank) const { return static_cast<u8>(0x3f | (vblank?0x80:0)); }
    u8 dsw2() const { return 0xeb; }
private: InputState state_;
};
}

#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"
namespace board_donkeykong3 {
struct InputState {
    bool p1_up,p1_down,p1_left,p1_right,p1_jump;
    bool p2_up,p2_down,p2_left,p2_right,p2_jump;
    bool coin1,coin2,start1,start2;
    bool service1,service_test;
    InputState();
};
class DonkeyKongInput {
public:
    DonkeyKongInput();
    void reset();
    InputState& state(){return state_;} const InputState& state() const{return state_;}
    u8 readIN0() const; u8 readIN1() const;
    u8 readDSW0() const{return dsw0_;} u8 readDSW1() const{return dsw1_;}
    // Compatibility with the common frontend/headless CLI: DSW means SW2 / DSW0.
    u8 readDSW() const{return dsw0_;} void setDSW(u8 v){dsw0_=v;}
    void setDSW0(u8 v){dsw0_=v;} void setDSW1(u8 v){dsw1_=v;}
private: InputState state_; u8 dsw0_,dsw1_;
};
}

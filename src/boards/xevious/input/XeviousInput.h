#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"
namespace board_xevious {
struct InputState {
    bool p1_up=false,p1_down=false,p1_left=false,p1_right=false;
    bool p2_up=false,p2_down=false,p2_left=false,p2_right=false;
    bool p1_fire=false,p2_fire=false,p1_bomb=false,p2_bomb=false;
    bool coin1=false,coin2=false,start1=false,start2=false;
    bool service1=false,service_test=false;
};
class XeviousInput {
public:
    XeviousInput() { reset(); }
    void reset();
    void releaseMomentaryInputs();
    InputState& state(){return state_;} const InputState& state() const{return state_;}
    u8 readIN0() const; // directions, active low
    u8 readIN1() const; // fire/start/coin/service/test, active low
    u8 readDSWA() const { return dswa_; }
    u8 readDSWB() const;
    void setDSWA(u8 v){dswa_=v;} void setDSWB(u8 v){dswb_=v;}
private:
    InputState state_;
    u8 dswa_=0xff, dswb_=0xff;
};
}

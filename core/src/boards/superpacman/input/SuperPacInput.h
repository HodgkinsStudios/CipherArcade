// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <cstring>
namespace board_superpacman {
struct InputState {
 bool p1_up,p1_down,p1_left,p1_right,p1_button;
 bool p2_up,p2_down,p2_left,p2_right,p2_button;
 bool coin1,coin2,start1,start2,service1,service_test,rack_advance,cocktail_cabinet;
};
class SuperPacInput {
public:
 SuperPacInput(){reset();}
 void reset(){std::memset(&state_,0,sizeof(state_)); dsw1_=0xf7; dsw2_=0xff;}
 InputState& state(){return state_;} const InputState& state()const{return state_;}
 // 56XX #0 ports are active low and Super Pac-Man uses a 4-way stick.
 u8 p1()const{u8 v=0x0f;if(state_.p1_up)v&=~0x01;if(state_.p1_right)v&=~0x02;if(state_.p1_down)v&=~0x04;if(state_.p1_left)v&=~0x08;return v;}
 u8 p2()const{u8 v=0x0f;if(state_.p2_up)v&=~0x01;if(state_.p2_right)v&=~0x02;if(state_.p2_down)v&=~0x04;if(state_.p2_left)v&=~0x08;return v;}
 u8 buttons()const{u8 v=0x0f;if(state_.p1_button)v&=~0x01;if(state_.p2_button)v&=~0x02;if(state_.start1)v&=~0x04;if(state_.start2)v&=~0x08;return v;}
 u8 coins()const{u8 v=0x0f;if(state_.coin1)v&=~0x01;if(state_.coin2)v&=~0x02;if(state_.service1)v&=~0x08;return v;}
 u8 dsw0()const{u8 v=0x0f;if(state_.cocktail_cabinet)v&=~0x04;if(state_.service_test)v&=~0x08;return v;}
 // F1 mirrors MAME's Freeze / Rack Test toggle on SW1:8.
 u8 dsw1()const{u8 v=dsw1_;if(state_.rack_advance)v&=~0x80;return v;}
 u8 dsw2()const{return dsw2_;}
 void setDsw1(u8 v){dsw1_=v;} void setDsw2(u8 v){dsw2_=v;}
private: InputState state_;u8 dsw1_,dsw2_;
};
}

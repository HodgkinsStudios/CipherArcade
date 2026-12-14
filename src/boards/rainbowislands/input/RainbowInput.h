#pragma once
#include "../core/Types.h"
namespace board_rainbowislands {
struct InputState {
 bool p1_up,p1_down,p1_left,p1_right,p1_button1,p1_button2;
 bool p2_up,p2_down,p2_left,p2_right,p2_button1,p2_button2;
 bool coin1,coin2,start1,start2,service1,service_test,cocktail_cabinet;
};
class RainbowInput {
public:
 RainbowInput(){reset();}
 void reset(){ state_={}; dsw1_=0xfe; dsw2_=0xbf; }
 void releaseMomentaryInputs(){ bool cab=state_.cocktail_cabinet,test=state_.service_test; state_={}; state_.cocktail_cabinet=cab; state_.service_test=test; }
 InputState& state(){return state_;} const InputState& state()const{return state_;}
 u8 readDSW1()const{
  // Taito DSWA bit 2 is the active-low service/test DIP switch.
  u8 v=dsw1_;
  // DSWA bit 0 selects the cabinet wiring: 0=upright, 1=cocktail.
  if(state_.cocktail_cabinet)v|=0x01u;else v&=(u8)~0x01u;
  if(state_.service_test)v&=(u8)~0x04u;
  return v;
 } u8 readDSW2()const{return dsw2_;}
 void setDSW1(u8 v){dsw1_=v;} void setDSW2(u8 v){dsw2_=v;}
 u8 cchipStartService()const { u8 v=0xff; if(state_.start2)v&=~0x20; if(state_.start1)v&=~0x40; if(state_.service1)v&=~0x80; return v; }
 u8 cchipCoins()const { u8 v=0xfc; if(state_.coin1)v|=1; if(state_.coin2)v|=2; return v; }
 u8 cchipP1()const { u8 v=0xff; if(state_.p1_left)v&=~0x10; if(state_.p1_right)v&=~0x20; if(state_.p1_button1)v&=~0x40; if(state_.p1_button2)v&=~0x80; return v; }
 u8 cchipP2()const { u8 v=0xff; if(state_.p2_left)v&=~0x08; if(state_.p2_right)v&=~0x10; if(state_.p2_button1)v&=~0x20; if(state_.p2_button2)v&=~0x40; return v; }
private: InputState state_; u8 dsw1_,dsw2_;
};
}

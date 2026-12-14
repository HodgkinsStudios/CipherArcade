#include "SpaceInvadersInput.h"
namespace invemu {
void SpaceInvadersInput::reset(){
    state_=InputState();
    lives_=3;
    bonus_at_1000_=false;
    coin_info_off_=false;
    sw5_=sw6_=sw7_=sw8_=false;
}
void SpaceInvadersInput::releaseMomentaryInputs(){
    bool cocktail=state_.cocktail;
    state_=InputState();
    state_.cocktail=cocktail;
}
u8 SpaceInvadersInput::readPort0() const {
    // Exact Midway Space Invaders PCB #739 IN0 wiring used by the supplied
    // invaders.h/g/f/e ROM set.  Bit 3 is an active-low unused input and is
    // therefore high.  In an upright cabinet SW5-8 and P1 controls are
    // visible; the cocktail PCB gates SW5-7 and the P1 controls high.
    if(state_.cocktail) return u8(0xfe | (sw8_?0x01:0x00));

    u8 v=0x08;
    if(sw8_) v|=0x01;
    if(sw7_) v|=0x02;
    if(sw6_) v|=0x04;
    if(state_.p1_fire) v|=0x10;
    if(state_.p1_left) v|=0x20;
    if(state_.p1_right) v|=0x40;
    if(sw5_) v|=0x80;
    return v;
}
u8 SpaceInvadersInput::readPort1() const {
    // Midway PCB #739: coin and bit 3 are active-low.  Start and P1 controls
    // are active-high.  Bit 7 is active-high unused, so it idles low.
    u8 v=0x09;
    if(state_.coin1) v&=u8(~0x01);
    if(state_.start2) v|=0x02;
    if(state_.start1) v|=0x04;
    if(state_.p1_fire) v|=0x10;
    if(state_.p1_left) v|=0x20;
    if(state_.p1_right) v|=0x40;
    return v;
}
u8 SpaceInvadersInput::readPort2() const {
    u8 v=u8((lives_-3)&3);
    // Bit 2 is labelled TILI in software but is not connected on the Midway
    // PCB; keep it low even if a generic frontend tilt state is present.
    if(bonus_at_1000_) v|=0x08;
    const bool useP2=state_.cocktail;
    if(useP2?state_.p2_fire:state_.p1_fire) v|=0x10;
    if(useP2?state_.p2_left:state_.p1_left) v|=0x20;
    if(useP2?state_.p2_right:state_.p1_right) v|=0x40;
    if(coin_info_off_) v|=0x80;
    return v;
}
}

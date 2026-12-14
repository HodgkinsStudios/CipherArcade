#include "KingBallInput.h"
namespace board_kingballoon {
void KingBallInput::reset(){ state_=InputState(); coinage_=0x40; bonus_=0; three_lives_=true; speech_on_=true; }
void KingBallInput::releaseMomentaryInputs(){ bool cab=state_.cocktail_cabinet; state_=InputState(); state_.cocktail_cabinet=cab; }
u8 KingBallInput::readIN0(u8 mux) const {
    u8 v=0;
    if(state_.coin1) v|=0x01;
    if(state_.coin2) v|=0x02;
    if(state_.p1_left) v|=0x04;
    if(state_.p1_right) v|=0x08;
    if(state_.p1_fire) v|=0x10;
    if(state_.cocktail_cabinet) v|=0x20;
    const unsigned bit=unsigned(mux)&7U;
    u8 fake=0;
    if(state_.service_test) fake|=0x01;
    if(speech_on_) fake|=0x02;
    if((fake>>bit)&1U) v|=0x40;
    if(state_.service1) v|=0x80;
    return v;
}
u8 KingBallInput::readIN1(bool noiseBit) const {
    u8 v=coinage_;
    if(state_.start1) v|=0x01;
    if(state_.start2) v|=0x02;
    if(state_.p2_left) v|=0x04;
    if(state_.p2_right) v|=0x08;
    if(state_.p2_fire) v|=0x10;
    if(noiseBit) v|=0x20;
    return v;
}
u8 KingBallInput::readIN2() const { return (bonus_&3) | (three_lives_?0x04:0x00); }
}

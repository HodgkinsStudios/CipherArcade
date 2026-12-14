#pragma once
#include "../core/Types.h"
namespace board_kingballoon {
struct InputState {
    bool p1_up=false,p1_down=false,p1_left=false,p1_right=false,p1_fire=false;
    bool p2_up=false,p2_down=false,p2_left=false,p2_right=false,p2_fire=false;
    bool coin1=false,coin2=false,start1=false,start2=false;
    bool service1=false,service_test=false,rack_advance=false,cocktail_cabinet=false;
};
class KingBallInput {
public:
    KingBallInput(){reset();}
    void reset();
    void releaseMomentaryInputs();
    InputState& state(){return state_;}
    const InputState& state() const{return state_;}
    u8 readIN0(u8 muxSelect) const;
    u8 readIN1(bool noiseBit) const;
    u8 readIN2() const;
    void setCoinage(u8 v){coinage_=v&0xc0;}
    void setBonus(u8 v){bonus_=v&3;}
    void setLives3(bool three){three_lives_=three;}
    void setSpeech(bool on){speech_on_=on;}
private:
    InputState state_;
    u8 coinage_=0x40;
    u8 bonus_=0x00;
    bool three_lives_=true;
    bool speech_on_=true;
};
}

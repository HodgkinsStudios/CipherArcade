#pragma once
#include "../core/Types.h"
namespace invemu {
struct InputState {
    bool p1_left=false,p1_right=false,p1_fire=false;
    bool p2_left=false,p2_right=false,p2_fire=false;
    bool coin1=false,start1=false,start2=false,tilt=false;
    bool cocktail=false;
};
class SpaceInvadersInput {
public:
    SpaceInvadersInput(){ reset(); }
    void reset();
    void releaseMomentaryInputs();
    InputState& state(){ return state_; }
    const InputState& state() const { return state_; }
    u8 readPort0() const;
    u8 readPort1() const;
    u8 readPort2() const;
    void setLives(int lives){ lives_=lives<3?3:(lives>6?6:lives); }
    int lives() const { return lives_; }
    void setBonusAt1000(bool v){ bonus_at_1000_=v; }
    bool bonusAt1000() const { return bonus_at_1000_; }
    void setCoinInfoOff(bool v){ coin_info_off_=v; }
    bool coinInfoOff() const { return coin_info_off_; }

    // Midway PCB #739 switch bank positions that are unused/unknown to the
    // game but are physically readable on IN0 in upright mode.
    void setSw5(bool v){ sw5_=v; }
    void setSw6(bool v){ sw6_=v; }
    void setSw7(bool v){ sw7_=v; }
    void setSw8(bool v){ sw8_=v; }
private:
    InputState state_;
    int lives_;
    bool bonus_at_1000_;
    bool coin_info_off_;
    bool sw5_,sw6_,sw7_,sw8_;
};
}

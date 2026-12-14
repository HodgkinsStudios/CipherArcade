#pragma once
#include "../core/Types.h"

namespace board_elevatoraction {

struct InputState {
    bool p1_up=false,p1_down=false,p1_left=false,p1_right=false;
    bool p1_button1=false,p1_button2=false;
    bool p2_up=false,p2_down=false,p2_left=false,p2_right=false;
    bool p2_button1=false,p2_button2=false;
    bool coin1=false,coin2=false,start1=false,start2=false;
    bool service1=false,tilt=false;
};

class ElevatorActionInput {
public:
    ElevatorActionInput();
    void reset();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }

    u8 readIN0() const;
    u8 readIN1() const;
    u8 readIN2() const;
    u8 readIN3() const;
    u8 readIN4(u8 soundStatusNibble) const;
    u8 dsw1() const { return dsw1_; }
    u8 dsw2() const { return dsw2_; }
    u8 dsw3() const { return dsw3_; }

private:
    static void activeLow(u8& v,u8 mask,bool asserted) { if(asserted) v &= static_cast<u8>(~mask); }
    InputState state_;
    u8 dsw1_,dsw2_,dsw3_;
};

} // namespace board_elevatoraction

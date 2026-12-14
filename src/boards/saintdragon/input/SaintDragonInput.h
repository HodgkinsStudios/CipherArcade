#pragma once
#include "../core/Types.h"
namespace board_saintdragon {
struct InputState {
    bool p1_up=false,p1_down=false,p1_left=false,p1_right=false,p1_button1=false,p1_button2=false;
    bool p2_up=false,p2_down=false,p2_left=false,p2_right=false,p2_button1=false,p2_button2=false;
    bool coin1=false,coin2=false,start1=false,start2=false,service1=false;
};
class SaintDragonInput {
public:
    SaintDragonInput() { reset(); }
    void reset() { state_ = InputState(); dsw_ = 0xffbf; }
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }
    u16 systemPort() const;
    u16 p1Port() const;
    u16 p2Port() const;
    u16 dswPort() const { return dsw_; }
    void setDsw(u16 v) { dsw_=v; }
private:
    InputState state_;
    u16 dsw_;
};
}

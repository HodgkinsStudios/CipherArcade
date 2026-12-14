// Created by Jacob Hodgkins

#pragma once
#include "../core/Types.h"
namespace board_digdugii {
struct InputState {
    bool p1_up=false,p1_down=false,p1_left=false,p1_right=false;
    bool p1_button1=false,p1_button2=false;
    bool p2_up=false,p2_down=false,p2_left=false,p2_right=false;
    bool p2_button1=false,p2_button2=false;
    bool coin1=false,coin2=false,start1=false,start2=false;

    // Board-maintenance / DIP inputs.  Defaults reproduce the Dig Dug II
    // (New Ver.) upright factory settings used by the reference driver.
    bool service1=false;       // service coin, COINS bit 3
    bool service_dip=false;    // SW1:1, active low
    bool service_mode=false;   // DSW0 bit 3, second service input
    bool cocktail=false;       // cabinet DIP, DSW0 bit 2 (false = upright)
    bool level_select=false;   // SW1:7 cheat DIP
    bool freeze=false;         // SW1:8 cheat/pause DIP
};
class DigDug2Input {
public:
    void reset() { state_=InputState(); }
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }
    u8 p1Port() const;
    u8 p2Port() const;
    u8 buttonPort() const;
    u8 coinPort() const;
    u8 dsw0() const;
    u8 dsw1() const;
    u8 dsw2() const { return 0xff; }
private:
    InputState state_;
};
}

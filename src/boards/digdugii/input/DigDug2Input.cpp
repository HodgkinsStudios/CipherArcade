// Created by Jacob Hodgkins

#include "DigDug2Input.h"
namespace board_digdugii {
static inline void activeLow(u8& v,u8 bit,bool asserted){ if(asserted)v=static_cast<u8>(v&~bit); }
u8 DigDug2Input::p1Port() const {u8 v=0x0f;activeLow(v,1,state_.p1_up);activeLow(v,2,state_.p1_right);activeLow(v,4,state_.p1_down);activeLow(v,8,state_.p1_left);return v;}
u8 DigDug2Input::p2Port() const {u8 v=0x0f;activeLow(v,1,state_.p2_up);activeLow(v,2,state_.p2_right);activeLow(v,4,state_.p2_down);activeLow(v,8,state_.p2_left);return v;}
u8 DigDug2Input::buttonPort() const {u8 v=0x0f;activeLow(v,1,state_.p1_button1);activeLow(v,2,state_.p2_button1);activeLow(v,4,state_.start1);activeLow(v,8,state_.start2);return v;}
u8 DigDug2Input::coinPort() const {u8 v=0x0f;activeLow(v,1,state_.coin1);activeLow(v,2,state_.coin2);activeLow(v,8,state_.service1);return v;}

u8 DigDug2Input::dsw0() const {
    // bit 0 P1 button 2, bit 1 cocktail P2 button 2,
    // bit 2 cabinet (1 upright / 0 cocktail), bit 3 service mode.
    u8 v=0x0f;
    activeLow(v,0x01,state_.p1_button2);
    activeLow(v,0x02,state_.p2_button2);
    activeLow(v,0x04,state_.cocktail);
    activeLow(v,0x08,state_.service_mode);
    return v;
}

u8 DigDug2Input::dsw1() const {
    // Factory defaults: 3 lives, 1C/1C, bonus 30k/80k/..., level select
    // off, freeze off.  Those defaults are all logic 1, hence 0xff.
    u8 v=0xff;
    activeLow(v,0x01,state_.service_dip);
    activeLow(v,0x40,state_.level_select);
    activeLow(v,0x80,state_.freeze);
    return v;
}
}

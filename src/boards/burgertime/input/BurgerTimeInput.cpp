#include "BurgerTimeInput.h"
namespace board_burgertime {
static u8 playerPort(bool r,bool l,bool u,bool d,bool b){u8 v=0xff;if(r)v&=~0x01;if(l)v&=~0x02;if(u)v&=~0x04;if(d)v&=~0x08;if(b)v&=~0x10;return v;}
u8 BurgerTimeInput::p1()const{return playerPort(state_.p1_right,state_.p1_left,state_.p1_up,state_.p1_down,state_.p1_button1);}
u8 BurgerTimeInput::p2()const{return playerPort(state_.p2_right,state_.p2_left,state_.p2_up,state_.p2_down,state_.p2_button1);}
u8 BurgerTimeInput::system()const{u8 v=0x3f;if(state_.start1)v&=~0x01;if(state_.start2)v&=~0x02;if(state_.tilt)v&=~0x04;if(state_.coin1)v|=0x40;if(state_.coin2)v|=0x80;return v;}
}

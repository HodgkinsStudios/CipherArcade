#include "SaintDragonInput.h"
namespace board_saintdragon {
static inline void activeLow(u16& v, unsigned bit, bool down) { if (down) v &= static_cast<u16>(~(1u<<bit)); }
u16 SaintDragonInput::systemPort() const {
    u16 v=0xffff;
    activeLow(v,0,state_.start1); activeLow(v,1,state_.start2);
    activeLow(v,5,state_.service1); activeLow(v,6,state_.coin1); activeLow(v,7,state_.coin2);
    return v;
}
u16 SaintDragonInput::p1Port() const {
    u16 v=0xffff;
    activeLow(v,0,state_.p1_right); activeLow(v,1,state_.p1_left);
    activeLow(v,2,state_.p1_down); activeLow(v,3,state_.p1_up);
    activeLow(v,4,state_.p1_button1); activeLow(v,5,state_.p1_button2); return v;
}
u16 SaintDragonInput::p2Port() const {
    u16 v=0xffff;
    activeLow(v,0,state_.p2_right); activeLow(v,1,state_.p2_left);
    activeLow(v,2,state_.p2_down); activeLow(v,3,state_.p2_up);
    activeLow(v,4,state_.p2_button1); activeLow(v,5,state_.p2_button2); return v;
}
}

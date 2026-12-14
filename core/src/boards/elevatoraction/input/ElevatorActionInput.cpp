#include "ElevatorActionInput.h"
namespace board_elevatoraction {
ElevatorActionInput::ElevatorActionInput(){ reset(); }
void ElevatorActionInput::reset(){ state_=InputState(); dsw1_=0x7f; dsw2_=0x00; dsw3_=0xfd; }
u8 ElevatorActionInput::readIN0() const {
    u8 v=0xff; activeLow(v,0x01,state_.p1_left); activeLow(v,0x02,state_.p1_right);
    activeLow(v,0x04,state_.p1_down); activeLow(v,0x08,state_.p1_up);
    activeLow(v,0x10,state_.p1_button1); activeLow(v,0x20,state_.p1_button2); return v;
}
u8 ElevatorActionInput::readIN1() const {
    u8 v=0xff; activeLow(v,0x01,state_.p2_left); activeLow(v,0x02,state_.p2_right);
    activeLow(v,0x04,state_.p2_down); activeLow(v,0x08,state_.p2_up);
    activeLow(v,0x10,state_.p2_button1); activeLow(v,0x20,state_.p2_button2); return v;
}
u8 ElevatorActionInput::readIN2() const {
    u8 v=0xff; activeLow(v,0x10,state_.coin2); activeLow(v,0x20,state_.coin1);
    activeLow(v,0x40,state_.start1); activeLow(v,0x80,state_.start2); return v;
}
u8 ElevatorActionInput::readIN3() const {
    u8 v=0xef; if(state_.service1) v|=0x10; activeLow(v,0x20,state_.tilt); return v;
}
u8 ElevatorActionInput::readIN4(u8 sound) const { return static_cast<u8>(0x0f | ((sound & 0x0f)<<4)); }
} // namespace board_elevatoraction

#include "PolePositionInput.h"
#include <cstring>
namespace board_poleposition {
PolePositionInput::PolePositionInput(){ reset(); }
void PolePositionInput::reset(){
    std::memset(&state_,0,sizeof(state_)); dswa_=0xff; dswb_=0x6b; steer_=0x00; gearHigh_=false; lastGearButton_=false;
    analogSteeringValid_=analogAcceleratorValid_=analogBrakeValid_=false;
    analogSteering_=0;analogAccelerator_=analogBrake_=0;
}
void PolePositionInput::releaseMomentaryInputs(){ state_.coin1=state_.coin2=state_.service1=false; }
u8 PolePositionInput::in0(bool autoStart) {
    if (state_.start1 && !lastGearButton_) gearHigh_ = !gearHigh_;
    lastGearButton_ = state_.start1;
    u8 v=0xff;
    if (gearHigh_) v &= ~0x02; // latching gear-change switch, active low
    if (autoStart) v &= ~0x04; // SB0=0 forces the active-low automatic-start input
    if (state_.coin1) v &= ~0x10;
    if (state_.coin2) v &= ~0x20;
    if (state_.service1) v &= ~0x40;
    if (state_.service_test) v &= ~0x80;
    return v;
}
u8 PolePositionInput::accelerator() const { return analogAcceleratorValid_?analogAccelerator_:(state_.p1_up ? 0x90 : 0x00); }
u8 PolePositionInput::brake() const { return analogBrakeValid_?analogBrake_:(state_.p1_down ? 0x90 : 0x00); }
void PolePositionInput::frameTick(){
    if(analogSteeringValid_){steer_=analogSteering_;return;}
    if (state_.p1_left && !state_.p1_right) steer_ = static_cast<u8>(steer_-4);
    else if (state_.p1_right && !state_.p1_left) steer_ = static_cast<u8>(steer_+4);
}
u8 PolePositionInput::steering() const { return analogSteeringValid_?analogSteering_:steer_; }
void PolePositionInput::setAnalogDriving(bool sv,u8 s,bool av,u8 a,bool bv,u8 b){
    analogSteeringValid_=sv;analogSteering_=s;
    analogAcceleratorValid_=av;analogAccelerator_=a;
    analogBrakeValid_=bv;analogBrake_=b;
}
}

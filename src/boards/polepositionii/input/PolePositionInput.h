#pragma once
#include "../core/Types.h"
namespace board_polepositionii {

// Frontend-compatible logical state. For Pole Position the P1 directional
// fields are repurposed as the four driving controls:
// left/right = steering, up = accelerator, down = brake, start1 = gear.
struct InputState {
    bool p1_up, p1_down, p1_left, p1_right;
    bool p2_up, p2_down, p2_left, p2_right;
    bool coin1, coin2, start1, start2;
    bool service1, service_test, rack_advance, cocktail_cabinet;
};

class PolePositionInput {
public:
    PolePositionInput();
    void reset();
    void releaseMomentaryInputs();
    InputState& state() { return state_; }
    const InputState& state() const { return state_; }
    u8 in0(bool autoStart);
    u8 dswa() const { return dswa_; }
    u8 dswb() const { return dswb_; }
    void setDSWA(u8 v){dswa_=v;} void setDSWB(u8 v){dswb_=v;}
    u8 accelerator() const;
    u8 brake() const;
    void frameTick();
    u8 steering() const;
    // steeringAxis is a host absolute axis in the Linux joystick range
    // [-32767,+32767].  Pole Position's cabinet steering is an incremental
    // encoder/dial, so an absolute stick/wheel axis is interpreted as
    // relative dial velocity (matching MAME's IPT_DIAL handling).
    void setAnalogDriving(bool steeringValid,int steeringAxis,
                          bool acceleratorValid,u8 accelerator,
                          bool brakeValid,u8 brake);
private:
    InputState state_;
    u8 dswa_, dswb_, steer_;
    bool gearHigh_, lastGearButton_;
    bool analogSteeringValid_,analogAcceleratorValid_,analogBrakeValid_;
    int analogSteeringAxis_;
    u8 analogAccelerator_,analogBrake_;

    // MAME's relative analog field keeps an accumulator in units where one
    // dial count is 512.  Keeping the same representation preserves the
    // fractional 30% steering sensitivity and key-delta behavior instead of
    // rounding every video frame.
    long long steerAccum_;
};
}

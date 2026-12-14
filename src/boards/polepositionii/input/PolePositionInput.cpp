#include "PolePositionInput.h"
#include <cstring>
namespace board_polepositionii {
PolePositionInput::PolePositionInput(){ reset(); }
void PolePositionInput::reset(){
    std::memset(&state_,0,sizeof(state_)); dswa_=0xff; dswb_=0xff; steer_=0x00; gearHigh_=false; lastGearButton_=false;
    analogSteeringValid_=analogAcceleratorValid_=analogBrakeValid_=false;
    analogSteeringAxis_=0;analogAccelerator_=analogBrake_=0;
    steerAccum_=0;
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
namespace {

// Linux's joystick API reports nominally -32767..+32767.  Keep the normal
// 15% host deadzone / 85% saturation range, then map stick deflection to the
// Pole Position driver's own default increment rate.  Pole Position defines
// PORT_SENSITIVITY(30) and PORT_KEYDELTA(4).  Using KEYDELTA(4) as the maximum
// stick velocity keeps a fully-held gamepad stick at the same steering rate as
// a fully-held default left/right control instead of making the stick 4x faster.
int normalizeRelativeDialAxis(int raw) {
    if (raw < -32767) raw = -32767;
    if (raw >  32767) raw =  32767;

    const int sign = raw < 0 ? -1 : 1;
    int mag = raw < 0 ? -raw : raw;
    const int dead = (32767 * 15) / 100;
    const int sat  = (32767 * 85) / 100;
    if (mag <= dead) return 0;
    if (mag >= sat) return sign * 65536;

    mag -= dead;
    const int span = sat - dead;
    const long long normalized = (static_cast<long long>(mag) * 65536 + span / 2) / span;
    return sign * static_cast<int>(normalized);
}

long long roundDivAwayFromZero(long long numerator, long long denominator) {
    if (numerator >= 0) return (numerator + denominator / 2) / denominator;
    return (numerator - denominator / 2) / denominator;
}

} // namespace

void PolePositionInput::frameTick(){
    // Original Pole Position/Pole Position II input-port defaults.
    constexpr long long kSteeringSensitivity = 30LL;
    constexpr long long kSteeringKeyDelta = 4LL;
    constexpr long long kRelativeUnitsPerDialCount = 512LL;
    constexpr long long kFullStickVelocity = kSteeringKeyDelta * kRelativeUnitsPerDialCount;

    if (analogSteeringValid_) {
        // A gamepad stick is absolute, while the cabinet wheel is an incremental
        // encoder.  Treat stick position as steering velocity, but cap full stick
        // at the same rate as the original driver's KEYDELTA(4).  This preserves
        // continuous steering without the previous 4x-over-sensitive full-stick
        // rate (which effectively behaved like KEYDELTA(16)).
        const long long axis = normalizeRelativeDialAxis(analogSteeringAxis_);
        steerAccum_ += roundDivAwayFromZero(axis * kFullStickVelocity, 65536LL);
    } else {
        // Keyboard/digital steering uses the original PORT_KEYDELTA(4).
        const long long keyDelta = kSteeringKeyDelta * kRelativeUnitsPerDialCount;
        if (state_.p1_left && !state_.p1_right) steerAccum_ -= keyDelta;
        else if (state_.p1_right && !state_.p1_left) steerAccum_ += keyDelta;
    }

    // Apply Pole Position's original PORT_SENSITIVITY(30), then MAME's 512:1 relative
    // field scale with nearest rounding.  Finally wrap exactly like an 8-bit
    // incremental dial/counter.
    const long long sensitive = roundDivAwayFromZero(steerAccum_ * kSteeringSensitivity, 100LL);
    const long long counts = roundDivAwayFromZero(sensitive, 512LL);
    long long wrapped = counts % 256LL;
    if (wrapped < 0) wrapped += 256LL;
    steer_ = static_cast<u8>(wrapped);
}
u8 PolePositionInput::steering() const { return steer_; }
void PolePositionInput::setAnalogDriving(bool sv,int s,bool av,u8 a,bool bv,u8 b){
    analogSteeringValid_=sv;analogSteeringAxis_=s;
    analogAcceleratorValid_=av;analogAccelerator_=a;
    analogBrakeValid_=bv;analogBrake_=b;
}
}

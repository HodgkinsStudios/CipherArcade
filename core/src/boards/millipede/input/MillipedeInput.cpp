// Created by Jacob Hodgkins
#include "MillipedeInput.h"
#include "../core/Timing.h"

namespace board_millipede {

MillipedeInput::MillipedeInput() { reset(); }
void MillipedeInput::reset() {
    state_=InputState();
    for(int i=0;i<4;++i) { track_[i]=old_[i]=sign_[i]=0; motion_phase_[i]=0; }
    // Canonical upright defaults from the Millipede switch definitions.
    dsw1_=0x14; // easy head/beetle/spider, 3 lives, 15000 bonus, score select on
    dsw2_=0x02; // 1 coin / 1 credit, no bonus coins, x1 coin mechs
}

void MillipedeInput::moveTrackball(int idx,int delta) {
    if (!delta) return;
    track_[idx]=static_cast<u8>(track_[idx]+delta);
}

void MillipedeInput::advanceFrame() {
    // Kept as a compatibility hook.  Trackball movement is intentionally not
    // applied as a single per-frame jump: the real board exposes a four-bit
    // quadrature counter and the game samples it roughly 240 times/second.
}

void MillipedeInput::advanceCycles(int cpuCycles, bool flipped) {
    if(cpuCycles<=0)return;
    if(!(state_.p1_up||state_.p1_down||state_.p1_left||state_.p1_right||
         state_.p2_up||state_.p2_down||state_.p2_left||state_.p2_right))return;

    // MAME defines Millipede's trackballs as SENSITIVITY(50), KEYDELTA(10).
    // Its analog pipeline therefore exposes five counter counts per held-key
    // frame, interpolated through the frame.  Spread those five counts over
    // board time rather than jumping the four-bit counter at vblank.  This is
    // crucial because the game polls the counter about 240 times/second.
    const int p1dx=(state_.p1_right?1:0)-(state_.p1_left?1:0);
    const int p1dy=(state_.p1_down ?1:0)-(state_.p1_up  ?1:0);
    const int p2dx=(state_.p2_right?1:0)-(state_.p2_left?1:0);
    const int p2dy=(state_.p2_down ?1:0)-(state_.p2_up  ?1:0);
    auto unit=[](int v){return v>0?1:(v<0?-1:0);};

    // An upright cabinet has one physical trackball shared by alternating
    // players.  Keep the separate frontend P2 bindings useful by treating
    // them as alternate bindings for that same trackball while VIDROT is not
    // selecting the cocktail controls.  In cocktail/rotated mode the second
    // trackball remains independent, matching the hardware mux.
    const int sharedDx=flipped?p1dx:unit(p1dx+p2dx);
    const int sharedDy=flipped?p1dy:unit(p1dy+p2dy);
    const int dir[4]={
        -sharedDx,                       // P1/upright X is reversed
         sharedDy,
         p2dx,
        -p2dy                            // cocktail Y reversed
    };
    const long long threshold=static_cast<long long>(MillipedeTiming::CpuCyclesPerFrame);
    for(int i=0;i<4;++i){
        motion_phase_[i]+=static_cast<long long>(dir[i])*cpuCycles*5LL;
        while(motion_phase_[i]>=threshold){moveTrackball(i,1);motion_phase_[i]-=threshold;}
        while(motion_phase_[i]<=-threshold){moveTrackball(i,-1);motion_phase_[i]+=threshold;}
    }
}

u8 MillipedeInput::readTrackball(int idx,u8 switchBits,bool dswSelect) {
    if (dswSelect) return static_cast<u8>((switchBits&0x7f)|sign_[idx]);
    const u8 n=track_[idx];
    if (n!=old_[idx]) { sign_[idx]=static_cast<u8>((n-old_[idx])&0x80); old_[idx]=n; }
    return static_cast<u8>((switchBits&0x70)|(old_[idx]&0x0f)|sign_[idx]);
}

u8 MillipedeInput::readIN0(bool vblank,bool dswSelect,bool flipped) {
    u8 p=0x04;                    // P8: English, bonus start choices = 0 + 1x
    const bool fire=state_.p1_fire||(!flipped&&state_.p2_fire);
    if (!fire) p|=0x10;
    if (!state_.start1) p|=0x20;
    if (vblank) p|=0x40;
    const int idx=flipped?2:0;
    return readTrackball(idx,p,dswSelect);
}

u8 MillipedeInput::readIN1(bool dswSelect,bool flipped) {
    u8 p=0x43; // unused 0,1,6 inactive + P8 credit/counter defaults
    if (!state_.p2_fire) p|=0x10;
    if (!state_.start2) p|=0x20;
    const int idx=flipped?3:1;
    return readTrackball(idx,p,dswSelect);
}

u8 MillipedeInput::readIN2(bool controlSelect) const {
    // The PCB multiplexes the joystick sources with CNTRLSEL. Millipede's
    // software has the P2 X inputs wired in an awkward order, so the known
    // board/driver behavior remaps the cocktail nibble into the P1 handler
    // when CNTRLSEL is asserted. Preserve the upper coin/tilt/service bits.
    u8 p=0xff;
    if (state_.p1_right) p &= ~0x01;
    if (state_.p1_left)  p &= ~0x02;
    if (state_.p1_down)  p &= ~0x04;
    if (state_.p1_up)    p &= ~0x08;
    if (state_.tilt)     p &= ~0x10;
    if (state_.coin1)    p &= ~0x20;
    if (state_.coin2)    p &= ~0x40;
    if (state_.service1) p &= ~0x80;

    if(controlSelect){
        u8 joy2=0x0f;
        if(state_.p2_right)joy2&=static_cast<u8>(~0x01);
        if(state_.p2_left) joy2&=static_cast<u8>(~0x02);
        if(state_.p2_down) joy2&=static_cast<u8>(~0x04);
        if(state_.p2_up)   joy2&=static_cast<u8>(~0x08);
        p=static_cast<u8>((p&0xf0)|((joy2&0x0a)>>1)|((joy2&0x05)<<1));
    }
    return p;
}

u8 MillipedeInput::readIN3() const {
    u8 p=0xff; // upright cabinet (bit5=1), service/test and unknowns inactive
    if (state_.p2_right) p &= ~0x01;
    if (state_.p2_left) p &= ~0x02;
    if (state_.p2_down) p &= ~0x04;
    if (state_.p2_up) p &= ~0x08;
    if (state_.service_test) p &= ~0x80;
    return p;
}

} // namespace board_millipede

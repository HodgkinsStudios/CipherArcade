#pragma once
#include "../core/Types.h"
#include "Ym2151Synth.h"
#include <array>
#include <vector>

namespace board_pacmania {
class PacmanAudio {
public:
    PacmanAudio();
    void reset();
    void tickCus30(const std::array<u8,0x400>& ram,int samples);
    u8 cus30RegisterRead(int offset,u8 stored) const;
    void setDac(int channel,u8 value);
    void setDacGain(u8 port2);
    void ymWrite(u8 reg,u8 data);
    void ymCsmTrigger();
    u64 ymSamplesGenerated() const { return ym_.samplesGenerated(); }
    void copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex) const;
    u64 samplesGenerated()const{return generated_;}
private:
    struct Voice{u32 counter;u32 noiseCounter;u32 noiseSeed;int noiseState;int noiseHold;Voice():counter(0),noiseCounter(0),noiseSeed(1),noiseState(0),noiseHold(0){}};
    struct StereoFrame { s16 left,right; StereoFrame(s16 l=0,s16 r=0):left(l),right(r){} };
    StereoFrame sampleOne(const std::array<u8,0x400>& ram);
    std::array<Voice,8> v_;
    Ym2151Synth ym_;
    u64 ym_resample_phase_;
    int ym_prev_l_,ym_prev_r_,ym_curr_l_,ym_curr_r_;
    u8 dac_[2];
    int dac_gain_[2];
    std::vector<StereoFrame> ring_;std::size_t start_,count_;u64 base_,generated_;
};
}

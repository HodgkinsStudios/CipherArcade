#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"
#include <array>
#include <vector>
#include <cstddef>
namespace board_xevious {
class XeviousAudio {
public:
    XeviousAudio();
    void reset();
    void setEnabled(bool v){enabled_=v;} bool enabled() const{return enabled_;}
    void setWaveformPROM(const std::vector<u8>& p);
    void writeRegister(u8 index,u8 value);
    // Real Namco 54XX firmware drives these three 4-bit DAC inputs.
    void set54xxOutputs(u8 ch0,u8 ch1,u8 ch2);
    std::array<u8,3> outputs54xx() const{return out54_;}
    void tick(int cpuCycles);
    void copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex) const;
private:
    struct Voice { u32 frequency=0, accumulator=0; u8 waveform=0,volume=0; };
    struct Biquad {
        double b0=0,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
        void configureBandPass(double sampleRate,double frequency,double q,double gain=1.0);
        void reset(){z1=z2=0;}
        double process(double x);
    };
    bool enabled_=true,waveform_ready_=false;
    std::array<u8,0x20> regs_{}; std::array<Voice,3> voices_{}; std::array<s8,0x100> waveform_{};
    std::array<u8,3> out54_{{0,0,0}};
    std::array<Biquad,3> filter54_{};
    std::vector<s16> ring_; std::size_t ring_start_=0,ring_count_=0; u64 base_index_=0,total_samples_=0; u32 cycle_rem_=0;
    void rebuild(int index); s16 sample(); void append(s16 v);
    static double dac54(u8 nibble);
};
}

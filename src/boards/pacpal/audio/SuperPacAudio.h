// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_pacpal {
struct SuperPacVoice {u32 frequency,counter;u8 waveform,volume;};
class SuperPacAudio {
public:
 SuperPacAudio(); void reset(); void setEnabled(bool e){enabled_=e;} bool enabled()const{return enabled_;}
 void setWaveformPROM(const std::vector<u8>& p); void writeRegister(u8 i,u8 v); u8 registerValue(u8 i)const{return regs_[i&63];}
 inline void tick(int cpuCycles){if(cpuCycles<=0)return;const unsigned t=cycleRem_+unsigned(cpuCycles);const unsigned n=t>>3;cycleRem_=t&7u;if(n)generate(n);}
 void copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex)const;
 u64 samplesGenerated()const{return generated_;}
private:
 s16 sample(); void append(s16 s); void rebuild(int ch); void generate(unsigned count);
 bool enabled_;std::array<u8,64> regs_;std::array<SuperPacVoice,8> voices_;std::array<s8,256>wave_;bool waveReady_;u8 activeMask_;u32 cycleRem_;u64 generated_,base_;std::vector<s16> ring_;std::size_t start_,count_;
};
}

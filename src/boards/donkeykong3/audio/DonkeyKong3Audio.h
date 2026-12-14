#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"
#include "../cpu/M6502.h"
#include "../rom/EmbeddedDonkeyKong3ROM.h"
#include <array>
#include <vector>
namespace board_donkeykong3 {
class DonkeyKong3Audio {
public:
 DonkeyKong3Audio(); void installRom(const EmbeddedDonkeyKong3RomSet*r); void powerOnReset(); void reset();
 void setLatch(int n,u8 v); void setResetLine(bool released); void requestVblankNmi(); void advanceMainCpuClocks(int clocks);
 void copySamplesSince(u64 cursor,std::vector<s16>&out,u64&next)const; u64 sampleCount()const{return total_samples_;}
 u64 cumulativeAudioHash()const{return audio_hash_;} int cumulativeAudioPeak()const{return audio_peak_;}
 u16 soundCpu1PC()const;u16 soundCpu2PC()const;u64 soundCpu1Cycles()const;u64 soundCpu2Cycles()const;u64 unsupportedOpcodes()const;
 u64 apuWriteCount(int chip,u16 address)const;
 const std::array<u64,256>& sound1OpcodeCounts()const; const std::array<u64,256>& sound2OpcodeCounts()const;
private:
 struct Apu {
  struct Env{bool loop=false,constant=false,start=false;int period=0,divider=0,decay=0;void write(u8 v){loop=v&0x20;constant=v&0x10;period=v&15;}void quarter(){if(start){start=false;decay=15;divider=period;}else if(divider==0){divider=period;if(decay)decay--;else if(loop)decay=15;}else divider--;}int out()const{return constant?period:decay;}};
  struct Pulse{Env env;bool enabled=false,ch1=false;int length=0,duty=0,seq=0,period=0,timer=0;bool swEnable=false,swNeg=false,swReload=false;int swPeriod=0,swShift=0,swDiv=0;void control(u8);void sweep(u8);void low(u8);void high(u8);void tick();void half();int target()const;int out()const;};
  struct Triangle{bool enabled=false,control=false,reloadFlag=false;int reload=0,linear=0,length=0,period=0,timer=0,seq=0;void tick();int out()const;};
  struct Noise{Env env;bool enabled=false,mode=false;int length=0,period=4,timer=0;u16 shift=1;void tick();int out()const;};
  Pulse p1,p2; Triangle tri; Noise noise; int dac=0; int frame=0; bool odd=false; bool fiveStep=false; bool irqInhibit=true;
  int frameWriteDelay=0,pendingFrameValue=-1; u64 cpuCycles=0;
  Apu(); void reset(); void write(u16,u8); u8 status()const; void clock(); float output()const; void quarter(); void half(); void applyFrameWrite(u8);
 };
 struct Chip: public M6502Bus {
  const std::array<u8,0x2000>*rom=0; std::array<u8,0x800>ram; M6502 cpu; Apu apu; DonkeyKong3Audio*owner=0;
  int index=0; bool resetHeld=true; int instrRemain=0; bool pendingApuWrite=false; u16 pendingApuAddr=0; u8 pendingApuValue=0;
  u64 activeClocks=0; std::array<u64,0x18> apuWrites;
  Chip();u8 cpuRead(u16)override;void cpuWrite(u16,u8)override;void powerOn();void releaseReset();void assertReset();void commitApuWrite();void clock();
 };
 void emitSample(); const EmbeddedDonkeyKong3RomSet*rom_;std::array<u8,3>latches_;Chip chips_[2];u64 sound_phase_;u64 sample_phase_,total_samples_;std::vector<s16> ring_;size_t ringWrite_,ringCount_;u64 audio_hash_;int audio_peak_;
};}

// Created by Jacob Hodgkins

#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
namespace board_digdugii {
class Namco15xxAudio {
public:
    // The 15XX is clocked at 24 kHz on this board.  MAME's verified model
    // oversamples it by 8, yielding the exact 192 kHz internal stream used here.
    static const int SampleRate=192000;
    static const std::size_t CaptureCapacity=static_cast<std::size_t>(SampleRate)*4;

    Namco15xxAudio();
    void reset();
    void setWavePROM(const std::array<u8,0x100>& p);
    void setEnabled(bool e){enabled_=e;}
    void setEnabledAt(bool e,u64 absoluteCpuCycle);
    bool enabled()const{return enabled_;}
    void writeRegister(u8 off,u8 data);
    void writeRegisterAt(u8 off,u8 data,u64 absoluteCpuCycle);
    u8 readRegister(u8 off)const{return regs_[off&0x3f];}
    void advanceCpuCycles(u64 absoluteCpuCycle);
    void copySamplesSince(u64 cursor,std::vector<s16>& out,u64& nextCursor)const;
    u64 samplesGenerated()const{return sampleCount_;}
    u64 outOfOrderSyncs()const{return outOfOrderSyncs_;}
private:
    struct Voice{u32 frequency=0,counter=0;u8 waveform=0,volume=0;};
    std::array<u8,0x100>waveProm_;
    std::array<s8,0x100>signedWave_;
    std::array<u8,0x40>regs_;
    std::array<Voice,8>voices_;
    bool enabled_;
    u64 lastCpuCycle_,sampleCount_,captureBase_,outOfOrderSyncs_;
    std::vector<s16>capture_;
    std::size_t captureStart_,captureSize_;
    void applyRegisterWrite(u8 off,u8 data);
    void pushCapture(s16 sample);
    void renderOne();
};
}

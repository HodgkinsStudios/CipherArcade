// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_mappy {

struct MappyVoice { u32 frequency, counter; u8 waveform, volume; };

struct MappyAudioCoreStateSnapshot {
    bool enabled;
    std::array<u8,64> registers;
    std::array<MappyVoice,8> voices;
    u32 cycle_remainder;
    u64 samples_generated;
};

struct MappyAudioStateSnapshot {
    bool enabled;
    std::array<u8,64> registers;
    std::array<MappyVoice,8> voices;
    u32 cycle_remainder;
    u64 samples_generated;
    u64 captured_sample_base_index;
    std::vector<s16> samples;
};

class MappyAudio {
public:
    MappyAudio();
    void reset();
    void setEnabled(bool e){enabled_=e;}
    bool enabled()const{return enabled_;}
    void setWaveformPROM(const std::vector<u8>& p);
    void writeRegister(u8 i,u8 v);
    u8 registerValue(u8 i)const{return regs_[i&63];}
    void tick(int cpuCycles);
    void copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex)const;
    u64 samplesGenerated()const{return generated_;}
    u64 capturedSampleBaseIndex() const { return base_; }
    std::size_t capturedSampleCount() const { return count_; }
    u32 cycleRemainder() const { return cycleRem_; }
    void clearSamples() { base_ = generated_; start_ = count_ = 0; }

    MappyAudioCoreStateSnapshot captureCoreState() const;
    void restoreCoreState(const MappyAudioCoreStateSnapshot& state);
    MappyAudioStateSnapshot captureState() const;
    void restoreState(const MappyAudioStateSnapshot& state);

private:
    s16 sample();
    void append(s16 s);
    void rebuild(int ch);
    bool enabled_;
    std::array<u8,64> regs_;
    std::array<MappyVoice,8> voices_;
    std::array<s8,256>wave_;
    bool waveReady_;
    u32 cycleRem_;
    u64 generated_,base_;
    std::vector<s16> ring_;
    std::size_t start_,count_;
};

} // namespace board_mappy

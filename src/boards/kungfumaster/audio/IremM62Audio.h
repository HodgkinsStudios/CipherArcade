#pragma once
#include "../core/Types.h"
#include <vector>
namespace board_kungfumaster {
class IremM62Audio {
public:
    IremM62Audio(); ~IremM62Audio();
    void reset();
    void setSoundROM(const std::vector<u8>& rom);
    void commandWrite(u8 value);
    u8 soundLatch() const;
    void tick(int mainCpuCycles);
    void copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex) const;
    u64 samplesGenerated() const{return samples_generated_;}
    u64 commandWrites() const{return command_writes_;}
    u64 ayWrites() const; u64 adpcmWrites() const; u16 soundPC() const;
    u64 percussionWrites() const; u64 percussionTransitions() const;
    double componentAcRms(int index) const;
    u64 clippedSamples() const;
    s64 mixerRawPeak() const; s64 mixerFilteredPeak() const;
    u64 firstClipSample() const; u64 lastClipSample() const;
    u32 soundInternalReadMask() const; u32 soundInternalWriteMask() const;
    u64 soundUndefinedOpcodes() const;
private:
    struct Impl; Impl* impl_;
    std::vector<s16> samples_;
    u64 samples_generated_,base_index_,command_writes_;
    u32 sample_main_remainder_,vck_main_remainder_;
    u64 sound_ratio_accum_;
};
}

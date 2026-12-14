// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include "Pokey.h"
#include <vector>

namespace board_millipede {
class MillipedeAudio {
public:
    static constexpr u32 IntermediateRate=192000;
    static constexpr u32 OutputRate=48000;
    MillipedeAudio();
    void reset();
    Pokey& pokey(int i){return pokey_[i&1];}
    const Pokey& pokey(int i)const{return pokey_[i&1];}
    void tick(int cpuCycles);
    void copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex)const;
    u64 samplesGenerated()const{return generated_;}
private:
    void append(s16 s);
    Pokey pokey_[2];
    u64 generated_;
    u64 base_;
    u64 rate_accum_;
    s32 decim_sum_;
    int decim_count_;
    std::vector<s16> ring_;
    std::size_t start_,count_;
};
}

#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_missilecommand {

class PokeyAudio {
public:
    PokeyAudio();
    void reset();
    void setAllPot(u8 v) { allpot_ = v; }
    u8 read(u8 reg);
    void write(u8 reg, u8 value);
    void tickPokeyClocks(int clocks);
    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    u64 samplesGenerated() const { return samples_generated_; }
    const std::array<u8,16>& registers() const { return regs_; }

private:
    struct Channel { int counter; bool output; Channel():counter(1),output(false){} };
    std::array<u8,16> regs_;
    std::array<Channel,4> ch_;
    std::array<int,4> divisors_;
    u8 allpot_;
    u32 poly4_, poly5_, poly9_, poly17_;
    u32 sample_phase_;
    u64 samples_generated_;
    u64 base_index_;
    std::size_t sample_head_;
    std::vector<s16> samples_;

    int computeDivisor(int channel) const;
    void updateDivisors();
    void clockPolys();
    void channelEvent(int channel);
    s16 mixSample() const;
    void appendSample(s16 s);
};

} // namespace board_missilecommand

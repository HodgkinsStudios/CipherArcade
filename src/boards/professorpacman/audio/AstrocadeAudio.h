#pragma once

#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_professorpacman {

struct AstrocadeChipState {
    std::array<u8, 8> reg;
    u8 master_count;
    u16 vibrato_clock;
    u8 noise_clock;
    u16 noise_state;
    u8 a_count, b_count, c_count;
    bool a_state, b_state, c_state;

    AstrocadeChipState();
};

class AstrocadeAudio {
public:
    AstrocadeAudio();

    void reset();
    void writeRegister(int chip, u8 reg, u8 data);
    u8 registerValue(int chip, u8 reg) const;

    // Advance by Z80/Astrocade-I/O clock cycles.
    void tick(int cpuCycles);

    const std::vector<s16>& pendingSamples() const;
    void clearSamples();
    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;

    u64 samplesGenerated() const { return samples_generated_; }

private:
    static int chipOutput(const AstrocadeChipState& c);
    static void clockOne(AstrocadeChipState& c);
    static s16 routedChipSample(const AstrocadeChipState& c);
    void emitPcmSample();
    void appendCapturedFrame(s16 left, s16 right);
    void copyCapturedSamples(std::vector<s16>& out) const;

    std::array<AstrocadeChipState, 2> chip_;

    // Rational source-clock -> 192 kHz conversion accumulator.
    u64 pcm_phase_;

    static const std::size_t MaxCapturedFrames = 192000;
    std::vector<s16> sample_ring_;
    std::size_t ring_start_;
    std::size_t ring_count_;
    mutable std::vector<s16> linear_cache_;
    mutable bool cache_valid_;
    u64 samples_generated_;
    u64 captured_base_;
};

} // namespace board_professorpacman

#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>
#include <cstddef>

namespace board_pacland {

class PaclandAudio {
public:
    PaclandAudio();
    void reset();

    u8 readShared(u16 offset);
    void writeShared(u16 offset, u8 data);
    const std::array<u8,0x400>& sharedRam() const { return shared_; }

    // Pac-Land main CPU is 1.536 MHz and CUS30 is rendered internally at
    // 192 kHz, exactly one output sample per 8 main-CPU cycles.
    void tickMainCycles(int cycles);
    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    u64 samplesGenerated() const { return samples_generated_; }

private:
    struct Voice {
        u32 frequency;
        u32 counter;
        u8 volume;
        u8 waveform;
        bool noise;
        u32 noise_seed;
        u32 noise_counter;
        int noise_state;
        int noise_hold;
    };

    void updateRegister(unsigned reg, u8 data);
    s16 renderSample();
    int waveSample(const Voice& v) const;
    int noiseSample(Voice& v);
    void appendSample(s16 s);

    std::array<u8,0x400> shared_;
    std::array<u8,0x40> regs_;
    std::array<Voice,8> voices_;
    int cycle_remainder_;
    std::vector<s16> ring_;
    std::size_t ring_start_, ring_count_;
    u64 samples_generated_, sample_base_;
};

} // namespace board_pacland

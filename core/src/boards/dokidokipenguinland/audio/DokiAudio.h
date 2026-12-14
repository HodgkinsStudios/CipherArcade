#pragma once
#include "../core/Types.h"
#include "../core/Timing.h"
#include <array>
#include <vector>

namespace board_dokidokipenguinland {

class DokiAudio {
public:
    DokiAudio();
    void reset();
    void write(u8 value);
    void tick(int cpuCycles);

    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    u64 samplesGenerated() const { return samples_generated_; }

    const std::array<unsigned, 8>& registers() const { return registers_; }
    int lastRegister() const { return last_register_; }

private:
    static const std::size_t CaptureSize = 192000;
    void clockDividerTick();
    s16 currentOutput() const;
    void appendSample(s16 sample);
    void updateRegister(u8 data);
    void recalcTone(int channel);
    void recalcNoise();

    std::array<unsigned, 8> registers_;
    std::array<int, 4> period_;
    std::array<int, 4> count_;
    std::array<int, 4> output_;
    std::array<int, 4> volume_;
    std::array<int, 16> volume_table_;
    int last_register_;
    unsigned rng_;
    int divider_countdown_;

    u64 sample_phase_;
    u64 samples_generated_;
    u64 captured_base_;
    std::vector<s16> ring_;
    std::size_t ring_start_;
    std::size_t ring_count_;
};

} // namespace board_dokidokipenguinland

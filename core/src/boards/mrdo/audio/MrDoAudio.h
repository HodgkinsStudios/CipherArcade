#pragma once
#include "../core/Types.h"
#include "SN76489.h"
#include <vector>

namespace board_mrdo {

class MrDoAudio {
public:
    MrDoAudio();
    void reset();
    void writeChip1(u8 data) { chip1_.write(data); }
    void writeChip2(u8 data) { chip2_.write(data); }
    void tick(int cpuCycles);

    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    const std::vector<s16>& pendingSamples() const;
    void clearSamples();
    u64 samplesGenerated() const { return samples_generated_; }
    u64 capturedSampleBaseIndex() const { return sample_base_; }
    std::size_t capturedSampleCount() const { return sample_count_; }
    u64 registerWrites() const { return chip1_.writes() + chip2_.writes(); }

private:
    static const std::size_t CaptureCapacity = 192000;
    void appendSample(s16 sample);

    SN76489 chip1_;
    SN76489 chip2_;
    u64 sample_phase_;
    u64 samples_generated_;
    u64 sample_base_;
    std::vector<s16> samples_;
    std::size_t sample_head_;
    std::size_t sample_count_;
    mutable std::vector<s16> linearized_samples_;
};

} // namespace board_mrdo

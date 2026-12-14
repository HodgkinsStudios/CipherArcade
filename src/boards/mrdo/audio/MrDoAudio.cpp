#include "MrDoAudio.h"
#include "../core/Timing.h"
#include <algorithm>

namespace board_mrdo {

MrDoAudio::MrDoAudio() { reset(); }

void MrDoAudio::reset() {
    chip1_.reset();
    chip2_.reset();
    sample_phase_ = 0;
    samples_generated_ = 0;
    sample_base_ = 0;
    sample_head_ = 0;
    sample_count_ = 0;
    samples_.assign(CaptureCapacity, 0);
    linearized_samples_.clear();
    linearized_samples_.reserve(CaptureCapacity);
}

void MrDoAudio::appendSample(s16 s) {
    if (samples_.size() != CaptureCapacity) samples_.assign(CaptureCapacity, 0);

    if (sample_count_ < CaptureCapacity) {
        const std::size_t index = (sample_head_ + sample_count_) % CaptureCapacity;
        samples_[index] = s;
        ++sample_count_;
    } else {
        // Overwrite exactly the oldest retained sample.  This avoids the
        // O(n) vector erase/memmove that used to occur every few thousand
        // samples while preserving the same one-second capture horizon.
        samples_[sample_head_] = s;
        sample_head_ = (sample_head_ + 1) % CaptureCapacity;
        ++sample_base_;
    }
    ++samples_generated_;
}

void MrDoAudio::tick(int cpuCycles) {
    // CPU and both PSG input clocks are the same 4.1 MHz on Mr. Do!.  Advance
    // directly to each 192 kHz capture edge instead of iterating every input
    // clock.  The PSG clocks are still advanced before a coincident capture,
    // exactly matching the previous cycle-by-cycle ordering.
    while (cpuCycles > 0) {
        const u64 remainingPhase = MrDoTiming::CpuClockHz - sample_phase_;
        int clocksToSample = static_cast<int>(
            (remainingPhase + MrDoTiming::AudioSampleRateHz - 1) /
            MrDoTiming::AudioSampleRateHz);
        if (clocksToSample < 1) clocksToSample = 1;

        const int chunk = std::min(cpuCycles, clocksToSample);
        chip1_.tickInputClocks(chunk);
        chip2_.tickInputClocks(chunk);
        sample_phase_ += static_cast<u64>(chunk) * MrDoTiming::AudioSampleRateHz;
        cpuCycles -= chunk;

        if (sample_phase_ >= MrDoTiming::CpuClockHz) {
            sample_phase_ -= MrDoTiming::CpuClockHz;
            const int mixed = (static_cast<int>(chip1_.output()) +
                               static_cast<int>(chip2_.output())) / 2;
            appendSample(static_cast<s16>(mixed));
        }
    }
}

void MrDoAudio::copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const {
    out.clear();
    if (absoluteIndex > samples_generated_) absoluteIndex = sample_base_;
    if (absoluteIndex < sample_base_) absoluteIndex = sample_base_;

    const u64 end = sample_base_ + static_cast<u64>(sample_count_);
    if (absoluteIndex < end && sample_count_ != 0) {
        const std::size_t offset = static_cast<std::size_t>(absoluteIndex - sample_base_);
        std::size_t index = (sample_head_ + offset) % CaptureCapacity;
        std::size_t remaining = static_cast<std::size_t>(end - absoluteIndex);
        const std::size_t first = std::min(remaining, CaptureCapacity - index);
        out.insert(out.end(), samples_.begin() + static_cast<std::ptrdiff_t>(index),
                   samples_.begin() + static_cast<std::ptrdiff_t>(index + first));
        remaining -= first;
        if (remaining != 0)
            out.insert(out.end(), samples_.begin(),
                       samples_.begin() + static_cast<std::ptrdiff_t>(remaining));
    }
    nextIndex = samples_generated_;
}

const std::vector<s16>& MrDoAudio::pendingSamples() const {
    linearized_samples_.clear();
    if (sample_count_ == 0) return linearized_samples_;

    linearized_samples_.reserve(sample_count_);
    const std::size_t first = std::min(sample_count_, CaptureCapacity - sample_head_);
    linearized_samples_.insert(linearized_samples_.end(),
                               samples_.begin() + static_cast<std::ptrdiff_t>(sample_head_),
                               samples_.begin() + static_cast<std::ptrdiff_t>(sample_head_ + first));
    if (first < sample_count_)
        linearized_samples_.insert(linearized_samples_.end(), samples_.begin(),
                                   samples_.begin() + static_cast<std::ptrdiff_t>(sample_count_ - first));
    return linearized_samples_;
}

void MrDoAudio::clearSamples() {
    sample_head_ = 0;
    sample_count_ = 0;
    sample_base_ = samples_generated_;
    linearized_samples_.clear();
}

} // namespace board_mrdo

#include "DokiAudio.h"
#include <algorithm>
#include <cmath>

namespace board_dokidokipenguinland {
namespace {
const unsigned kFeedbackMask = 0x10000;
const unsigned kWhiteTap1 = 0x04;
const unsigned kWhiteTap2 = 0x08;
}

DokiAudio::DokiAudio() : ring_(CaptureSize) {
    double out = 32767.0 / 4.0;
    for (int i = 0; i < 15; ++i) {
        volume_table_[i] = static_cast<int>(out + 0.5);
        out /= 1.258925412; // 2 dB/step
    }
    volume_table_[15] = 0;
    reset();
}

void DokiAudio::reset() {
    registers_.fill(0);
    for (int i = 0; i < 4; ++i) {
        period_[i] = (i == 3) ? 0 : 0x400;
        count_[i] = 0;
        output_[i] = 0;
        volume_[i] = volume_table_[0];
    }
    last_register_ = 0;
    rng_ = kFeedbackMask;
    output_[3] = rng_ & 1u;
    // SN76489A tone/noise counters advance at input clock / 16.
    // MAME models this as a /8 chip divider on a clock/2 sound stream.
    divider_countdown_ = 16;
    sample_phase_ = 0;
    samples_generated_ = 0;
    captured_base_ = 0;
    ring_start_ = ring_count_ = 0;
}

void DokiAudio::recalcTone(int c) {
    const unsigned r = registers_[c * 2] & 0x3ffu;
    period_[c] = r ? static_cast<int>(r) : 0x400;
    if (c == 2 && (registers_[6] & 3u) == 3u) period_[3] = period_[2] << 1;
}

void DokiAudio::recalcNoise() {
    const unsigned n = registers_[6] & 7u;
    period_[3] = ((n & 3u) == 3u) ? (period_[2] << 1) : (1 << (5 + (n & 3u)));
    // TI SN76489A noise-register writes reload the LFSR, but do not
    // immediately force the noise output latch.  The output bit changes on
    // the next divided PSG counter event (matching MAME/hardware behavior).
    rng_ = kFeedbackMask;
}

void DokiAudio::updateRegister(u8 data) {
    int r;
    if (data & 0x80) {
        r = (data >> 4) & 7;
        last_register_ = r;
        registers_[r] = (registers_[r] & 0x3f0u) | (data & 0x0fu);
    } else {
        r = last_register_;
    }

    const int c = r >> 1;
    switch (r) {
        case 0: case 2: case 4:
            if ((data & 0x80) == 0)
                registers_[r] = (registers_[r] & 0x0fu) | ((static_cast<unsigned>(data) & 0x3fu) << 4);
            recalcTone(c);
            break;
        case 1: case 3: case 5: case 7:
            if ((data & 0x80) == 0)
                registers_[r] = (registers_[r] & 0x3f0u) | (data & 0x0fu);
            volume_[c] = volume_table_[data & 0x0f];
            break;
        case 6:
            if ((data & 0x80) == 0)
                registers_[6] = (registers_[6] & 0x3f0u) | (data & 0x0fu);
            recalcNoise();
            break;
    }
}

void DokiAudio::write(u8 value) { updateRegister(value); }

void DokiAudio::clockDividerTick() {
    for (int i = 0; i < 3; ++i) {
        if (--count_[i] <= 0) {
            output_[i] ^= 1;
            count_[i] = std::max(1, period_[i]);
        }
    }

    if (--count_[3] <= 0) {
        const bool a = (rng_ & kWhiteTap1) != 0;
        const bool b = (rng_ & kWhiteTap2) != 0;
        const bool white = (registers_[6] & 0x04u) != 0;
        const bool feedback = a != (b && white);
        rng_ >>= 1;
        if (feedback) rng_ |= kFeedbackMask;
        output_[3] = rng_ & 1u;
        count_[3] = std::max(1, period_[3]);
    }
}

s16 DokiAudio::currentOutput() const {
    int mix = 0;
    for (int i = 0; i < 4; ++i) if (output_[i]) mix += volume_[i];
    mix = std::max(-32768, std::min(32767, mix));
    return static_cast<s16>(mix);
}

void DokiAudio::appendSample(s16 sample) {
    if (ring_count_ == CaptureSize) {
        const std::size_t drop = 4096;
        ring_start_ = (ring_start_ + drop) % CaptureSize;
        ring_count_ -= drop;
        captured_base_ += drop;
    }
    ring_[(ring_start_ + ring_count_) % CaptureSize] = sample;
    ++ring_count_;
}

void DokiAudio::tick(int cpuCycles) {
    if (cpuCycles <= 0) return;

    // Event-step to the next PSG divider edge or PCM sample instead of walking
    // every 3.58 MHz CPU T-state. This preserves the ordering and state changes
    // of the cycle-by-cycle model while removing most hot-path iterations.
    int remaining = cpuCycles;
    while (remaining > 0) {
        const u64 phaseNeeded = static_cast<u64>(DokiTiming::CpuClockHz) - sample_phase_;
        const int cyclesToSample = static_cast<int>(
            (phaseNeeded + DokiTiming::AudioSampleRate - 1u) / DokiTiming::AudioSampleRate);
        const int step = std::min(remaining, std::min(divider_countdown_, cyclesToSample));

        divider_countdown_ -= step;
        sample_phase_ += static_cast<u64>(step) * DokiTiming::AudioSampleRate;
        remaining -= step;

        // At a shared edge the PSG counter changes first, then the output is
        // sampled, matching the previous per-cycle ordering.
        if (divider_countdown_ == 0) {
            divider_countdown_ = 16;
            clockDividerTick();
        }
        if (sample_phase_ >= DokiTiming::CpuClockHz) {
            sample_phase_ -= DokiTiming::CpuClockHz;
            appendSample(currentOutput());
            ++samples_generated_;
        }
    }
}

void DokiAudio::copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const {
    out.clear();
    const u64 newest = captured_base_ + ring_count_;
    u64 start = std::max(absoluteIndex, captured_base_);
    if (start > newest) start = newest;
    const std::size_t offset = static_cast<std::size_t>(start - captured_base_);
    const std::size_t count = ring_count_ - offset;
    out.reserve(count);
    for (std::size_t i = 0; i < count; ++i)
        out.push_back(ring_[(ring_start_ + offset + i) % CaptureSize]);
    nextIndex = newest;
}

} // namespace board_dokidokipenguinland

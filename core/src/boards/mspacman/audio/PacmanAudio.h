#pragma once

#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_mspacman {

struct AudioVoiceState {
    u32 frequency;
    u32 accumulator;
    u8 waveform;
    u8 volume;
};

struct PacmanAudioCoreStateSnapshot {
    bool enabled;
    std::array<u8, 0x20> registers;
    std::array<AudioVoiceState, 3> voices;
    u32 cycle_remainder;
    u64 samples_generated;
    u64 register_writes;
    u64 nonzero_register_writes;
};

struct PacmanAudioStateSnapshot {
    bool enabled;
    std::array<u8, 0x20> registers;
    std::array<AudioVoiceState, 3> voices;
    std::vector<s16> samples;
    u32 cycle_remainder;
    u64 samples_generated;
    u64 captured_sample_base_index;
    u64 register_writes;
    u64 nonzero_register_writes;
};

class PacmanAudio {
public:
    PacmanAudio();
    void reset();

    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool enabled() const { return enabled_; }

    void setWaveformPROM(const std::vector<u8>& prom);
    const std::vector<u8>& waveformPROM() const { return waveform_prom_; }

    void writeRegister(u8 index, u8 value);
    u8 registerValue(u8 index) const;

    const std::array<u8, 0x20>& registers() const { return registers_; }
    const std::array<AudioVoiceState, 3>& voices() const { return voices_; }

    // Advance the 192 kHz oversampled WSG by CPU T-states.  Samples are signed
    // 16-bit mono and kept in a bounded ring-like capture for AI/tests/frontends.
    void tick(int cpuCycles);
    const std::vector<s16>& pendingSamples() const;
    void clearSamples();
    u64 samplesGenerated() const { return samples_generated_; }
    u64 capturedSampleBaseIndex() const { return captured_sample_base_index_; }
    std::size_t capturedSampleCount() const { return sample_ring_count_; }
    // Copy all still-buffered samples from an absolute generated-sample cursor.
    // If a slow host fell behind the bounded capture window, the cursor is
    // clamped to the oldest retained sample rather than affecting emulation.
    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    u32 cycleRemainder() const { return cycle_remainder_; }
    u64 registerWrites() const { return register_writes_; }
    u64 nonZeroRegisterWrites() const { return nonzero_register_writes_; }

    PacmanAudioCoreStateSnapshot captureCoreState() const;
    void restoreCoreState(const PacmanAudioCoreStateSnapshot& state);
    PacmanAudioStateSnapshot captureState() const;
    void restoreState(const PacmanAudioStateSnapshot& state);

private:
    void rebuildVoiceForRegister(u8 index);
    s16 generateSample();

    bool enabled_;
    std::array<u8, 0x20> registers_;
    std::array<AudioVoiceState, 3> voices_;
    std::vector<u8> waveform_prom_;
    std::array<s8, 0x100> waveform_signed_;
    bool waveform_ready_;
    u8 active_voice_mask_;
    // Fixed storage for the bounded inspection/frontend capture. The original
    // public semantics evict 4096 oldest samples whenever the 192000-sample
    // window fills; ring metadata preserves that behavior without memmoving
    // ~376 KiB on every eviction.
    std::vector<s16> sample_ring_;
    std::size_t sample_ring_start_;
    std::size_t sample_ring_count_;
    mutable std::vector<s16> samples_linear_cache_;
    mutable bool samples_cache_valid_;
    void appendCapturedSample(s16 sample);
    void copyCapturedSamples(std::vector<s16>& out) const;
    u32 cycle_remainder_;
    u64 samples_generated_;
    u64 captured_sample_base_index_;
    u64 register_writes_;
    u64 nonzero_register_writes_;
};

} // namespace board_mspacman

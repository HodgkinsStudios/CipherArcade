#include "PacmanAudio.h"
#include "../core/Timing.h"
#include <algorithm>

namespace board_mspacman {

namespace {
const std::size_t kMaxCapturedSamples = 192000; // one second of deterministic inspection audio
}

PacmanAudio::PacmanAudio()
    : waveform_ready_(false), active_voice_mask_(0), sample_ring_(kMaxCapturedSamples),
      sample_ring_start_(0), sample_ring_count_(0), samples_cache_valid_(true) {
    waveform_signed_.fill(0);
    reset();
}

void PacmanAudio::reset() {
    enabled_ = false;
    registers_.fill(0);
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        voices_[i].frequency = 0;
        voices_[i].accumulator = 0;
        voices_[i].waveform = 0;
        voices_[i].volume = 0;
    }
    sample_ring_start_ = 0;
    sample_ring_count_ = 0;
    samples_linear_cache_.clear();
    samples_cache_valid_ = true;
    active_voice_mask_ = 0;
    cycle_remainder_ = 0;
    samples_generated_ = 0;
    captured_sample_base_index_ = 0;
    register_writes_ = 0;
    nonzero_register_writes_ = 0;
}

PacmanAudioCoreStateSnapshot PacmanAudio::captureCoreState() const {
    PacmanAudioCoreStateSnapshot s;
    s.enabled = enabled_;
    s.registers = registers_;
    s.voices = voices_;
    s.cycle_remainder = cycle_remainder_;
    s.samples_generated = samples_generated_;
    s.register_writes = register_writes_;
    s.nonzero_register_writes = nonzero_register_writes_;
    return s;
}

void PacmanAudio::restoreCoreState(const PacmanAudioCoreStateSnapshot& s) {
    enabled_ = s.enabled;
    registers_ = s.registers;
    voices_ = s.voices;
    active_voice_mask_ = 0;
    for (std::size_t i = 0; i < voices_.size(); ++i)
        if (voices_[i].volume != 0) active_voice_mask_ |= static_cast<u8>(1u << i);

    // The captured PCM ring is host/debug history, not emulated WSG state.
    // Compact save/rewind checkpoints intentionally discard it and restart the
    // capture cursor at the exact restored sample index.
    sample_ring_start_ = 0;
    sample_ring_count_ = 0;
    samples_linear_cache_.clear();
    samples_cache_valid_ = true;
    cycle_remainder_ = s.cycle_remainder;
    samples_generated_ = s.samples_generated;
    captured_sample_base_index_ = samples_generated_;
    register_writes_ = s.register_writes;
    nonzero_register_writes_ = s.nonzero_register_writes;
}

PacmanAudioStateSnapshot PacmanAudio::captureState() const {
    PacmanAudioStateSnapshot s;
    s.enabled = enabled_;
    s.registers = registers_;
    s.voices = voices_;
    copyCapturedSamples(s.samples);
    s.cycle_remainder = cycle_remainder_;
    s.samples_generated = samples_generated_;
    s.captured_sample_base_index = captured_sample_base_index_;
    s.register_writes = register_writes_;
    s.nonzero_register_writes = nonzero_register_writes_;
    return s;
}

void PacmanAudio::restoreState(const PacmanAudioStateSnapshot& s) {
    enabled_ = s.enabled;
    registers_ = s.registers;
    voices_ = s.voices;
    active_voice_mask_ = 0;
    for (std::size_t i = 0; i < voices_.size(); ++i)
        if (voices_[i].volume != 0) active_voice_mask_ |= static_cast<u8>(1u << i);
    sample_ring_start_ = 0;
    sample_ring_count_ = std::min<std::size_t>(s.samples.size(), kMaxCapturedSamples);
    for (std::size_t i = 0; i < sample_ring_count_; ++i) sample_ring_[i] = s.samples[i];
    samples_linear_cache_.assign(s.samples.begin(), s.samples.begin() + static_cast<std::ptrdiff_t>(sample_ring_count_));
    samples_cache_valid_ = true;
    cycle_remainder_ = s.cycle_remainder;
    samples_generated_ = s.samples_generated;
    captured_sample_base_index_ = s.captured_sample_base_index;
    register_writes_ = s.register_writes;
    nonzero_register_writes_ = s.nonzero_register_writes;
}

void PacmanAudio::clearSamples() {
    sample_ring_start_ = 0;
    sample_ring_count_ = 0;
    samples_linear_cache_.clear();
    samples_cache_valid_ = true;
    captured_sample_base_index_ = samples_generated_;
}

void PacmanAudio::copyCapturedSamples(std::vector<s16>& out) const {
    out.clear();
    out.reserve(sample_ring_count_);
    if (sample_ring_count_ == 0) return;
    const std::size_t first = std::min(sample_ring_count_, kMaxCapturedSamples - sample_ring_start_);
    out.insert(out.end(), sample_ring_.begin() + static_cast<std::ptrdiff_t>(sample_ring_start_),
               sample_ring_.begin() + static_cast<std::ptrdiff_t>(sample_ring_start_ + first));
    const std::size_t second = sample_ring_count_ - first;
    if (second != 0)
        out.insert(out.end(), sample_ring_.begin(), sample_ring_.begin() + static_cast<std::ptrdiff_t>(second));
}

const std::vector<s16>& PacmanAudio::pendingSamples() const {
    if (!samples_cache_valid_) {
        copyCapturedSamples(samples_linear_cache_);
        samples_cache_valid_ = true;
    }
    return samples_linear_cache_;
}

void PacmanAudio::copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const {
    out.clear();
    const u64 oldest = captured_sample_base_index_;
    const u64 newest = captured_sample_base_index_ + static_cast<u64>(sample_ring_count_);
    u64 start = absoluteIndex < oldest ? oldest : absoluteIndex;
    if (start > newest) start = newest;
    const std::size_t offset = static_cast<std::size_t>(start - oldest);
    const std::size_t wanted = sample_ring_count_ - offset;
    out.reserve(wanted);
    if (wanted != 0) {
        std::size_t pos = sample_ring_start_ + offset;
        if (pos >= kMaxCapturedSamples) pos -= kMaxCapturedSamples;
        const std::size_t first = std::min(wanted, kMaxCapturedSamples - pos);
        out.insert(out.end(), sample_ring_.begin() + static_cast<std::ptrdiff_t>(pos),
                   sample_ring_.begin() + static_cast<std::ptrdiff_t>(pos + first));
        const std::size_t second = wanted - first;
        if (second != 0)
            out.insert(out.end(), sample_ring_.begin(), sample_ring_.begin() + static_cast<std::ptrdiff_t>(second));
    }
    nextIndex = newest;
}

void PacmanAudio::appendCapturedSample(s16 sample) {
    if (sample_ring_count_ >= kMaxCapturedSamples) {
        // Preserve the original vector implementation's exact retention policy:
        // drop 4096 samples in one logical chunk, but do it by moving the ring
        // head instead of moving ~188k remaining elements in memory.
        const std::size_t drop = 4096;
        sample_ring_start_ += drop;
        if (sample_ring_start_ >= kMaxCapturedSamples) sample_ring_start_ -= kMaxCapturedSamples;
        sample_ring_count_ -= drop;
        captured_sample_base_index_ += drop;
    }
    std::size_t pos = sample_ring_start_ + sample_ring_count_;
    if (pos >= kMaxCapturedSamples) pos -= kMaxCapturedSamples;
    sample_ring_[pos] = sample;
    ++sample_ring_count_;
    samples_cache_valid_ = false;
}

void PacmanAudio::setWaveformPROM(const std::vector<u8>& prom) {
    waveform_prom_ = prom;
    if (waveform_prom_.size() > 0x100) waveform_prom_.resize(0x100);
    waveform_signed_.fill(0);
    waveform_ready_ = waveform_prom_.size() >= 0x100;
    for (std::size_t i = 0; i < waveform_prom_.size(); ++i)
        waveform_signed_[i] = static_cast<s8>(static_cast<int>(waveform_prom_[i] & 0x0F) - 8);
}

u8 PacmanAudio::registerValue(u8 index) const {
    return index < registers_.size() ? registers_[index] : 0xFF;
}

void PacmanAudio::writeRegister(u8 index, u8 value) {
    if (index >= registers_.size()) return;
    value &= 0x0F;
    ++register_writes_;
    if (value != 0) ++nonzero_register_writes_;
    if (registers_[index] == value) return;
    registers_[index] = value;
    rebuildVoiceForRegister(index);
}

void PacmanAudio::rebuildVoiceForRegister(u8 index) {
    // Exact Pac-Man register decoder used by the original 3-voice PROM WSG:
    // waveforms at 05/0a/0f; voice 0 has five frequency nibbles at 10-14,
    // voices 1/2 have four at 16-19 and 1b-1e; volumes at 15/1a/1f.
    int ch;
    if (index < 0x10) ch = (static_cast<int>(index) - 5) / 5;
    else if (index == 0x10) ch = 0;
    else ch = (static_cast<int>(index) - 0x11) / 5;
    if (ch < 0 || ch >= 3) return;

    const int relative = static_cast<int>(index) - ch * 5;
    AudioVoiceState& voice = voices_[static_cast<std::size_t>(ch)];
    if (relative == 0x05) {
        voice.waveform = static_cast<u8>(registers_[index] & 7);
        return;
    }
    if (relative >= 0x10 && relative <= 0x14) {
        u32 f = (ch == 0) ? registers_[0x10] : 0;
        f += static_cast<u32>(registers_[ch * 5 + 0x11]) << 4;
        f += static_cast<u32>(registers_[ch * 5 + 0x12]) << 8;
        f += static_cast<u32>(registers_[ch * 5 + 0x13]) << 12;
        f += static_cast<u32>(registers_[ch * 5 + 0x14]) << 16;
        voice.frequency = f;
        return;
    }
    if (relative == 0x15) {
        voice.volume = registers_[index];
        const u8 bit = static_cast<u8>(1u << ch);
        if (voice.volume != 0) active_voice_mask_ |= bit;
        else active_voice_mask_ &= static_cast<u8>(~bit);
    }
}

s16 PacmanAudio::generateSample() {
    if (!enabled_ || !waveform_ready_ || active_voice_mask_ == 0) return 0;

    int mix = 0;
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        if ((active_voice_mask_ & static_cast<u8>(1u << i)) != 0) {
            AudioVoiceState& v = voices_[i];
            const u32 pos = (v.accumulator >> 16) & 0x1F;
            const u32 address = (static_cast<u32>(v.waveform & 7) << 5) | pos;
            const int wave = waveform_signed_[address];
            mix += wave * static_cast<int>(v.volume);
            v.accumulator += v.frequency;
        }
        // MAME's stream path only advances a channel counter when volume is
        // non-zero, matching the historical Namco implementation.
    }

    // Match MAME's Namco WSG digital stream normalization: MIX_RES is
    // 128 * number_of_voices (3 for Pac-Man). Convert that normalized signal
    // to signed 16-bit PCM without introducing an arbitrary emulator gain.
    const int mixResolution = 128 * 3;
    int scaled = (mix * 32768) / mixResolution;
    if (scaled > 32767) scaled = 32767;
    if (scaled < -32768) scaled = -32768;
    return static_cast<s16>(scaled);
}

void PacmanAudio::tick(int cpuCycles) {
    if (cpuCycles <= 0) return;
    const u32 divisor = static_cast<u32>(PacmanTiming::CpuCyclesPerAudioSample);
    const u32 total = cycle_remainder_ + static_cast<u32>(cpuCycles);
    u32 sampleCount = total / divisor;
    cycle_remainder_ = total % divisor;
    while (sampleCount-- != 0) {
        appendCapturedSample(generateSample());
        ++samples_generated_;
    }
}

} // namespace board_mspacman

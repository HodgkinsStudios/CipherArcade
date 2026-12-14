#include "AstrocadeAudio.h"
#include "../core/Timing.h"
#include <algorithm>

namespace board_professorpacman {

AstrocadeChipState::AstrocadeChipState()
    : master_count(0), vibrato_clock(0), noise_clock(0), noise_state(0),
      a_count(0), b_count(0), c_count(0),
      a_state(false), b_state(false), c_state(false) {
    reg.fill(0);
}

AstrocadeAudio::AstrocadeAudio()
    : pcm_phase_(0), sample_ring_(MaxCapturedFrames * 2), ring_start_(0), ring_count_(0),
      cache_valid_(true), samples_generated_(0), captured_base_(0) {
    reset();
}

void AstrocadeAudio::reset() {
    chip_[0] = AstrocadeChipState();
    chip_[1] = AstrocadeChipState();
    pcm_phase_ = 0;
    ring_start_ = ring_count_ = 0;
    linear_cache_.clear();
    cache_valid_ = true;
    samples_generated_ = 0;
    captured_base_ = 0;
}

void AstrocadeAudio::writeRegister(int chip, u8 reg, u8 data) {
    if (chip < 0 || chip > 1) return;
    chip_[static_cast<std::size_t>(chip)].reg[reg & 7] = data;
}

u8 AstrocadeAudio::registerValue(int chip, u8 reg) const {
    if (chip < 0 || chip > 1) return 0xff;
    return chip_[static_cast<std::size_t>(chip)].reg[reg & 7];
}

int AstrocadeAudio::chipOutput(const AstrocadeChipState& c) {
    int out = 0;
    if (c.a_state) out += c.reg[6] & 0x0f;
    if (c.b_state) out += c.reg[6] >> 4;
    if (c.c_state) out += c.reg[5] & 0x0f;
    if ((c.reg[5] & 0x20) && (c.noise_state & 0x4000))
        out += c.reg[7] >> 4;
    return out;
}

void AstrocadeAudio::clockOne(AstrocadeChipState& c) {
    // Noise divider: 2-bit counter -> 4-bit counter -> 15-bit LFSR.
    c.noise_clock = static_cast<u8>(c.noise_clock + 1);
    if (c.noise_clock >= 64) {
        c.noise_clock = static_cast<u8>(c.noise_clock - 64);
        const u16 feedback = static_cast<u16>(~((c.noise_state >> 14) ^ (c.noise_state >> 13)) & 1);
        c.noise_state = static_cast<u16>(((c.noise_state << 1) | feedback) & 0x7fff);
        c.vibrato_clock = static_cast<u16>((c.vibrato_clock + 1) & 0x1fff);
    }

    c.master_count = static_cast<u8>(c.master_count + 1);
    if (c.master_count != 0) return;

    c.master_count = static_cast<u8>(~c.reg[0]);

    if ((c.reg[5] & 0x10) == 0) {
        // Vibrato mux.
        if (((c.vibrato_clock >> (c.reg[4] >> 6)) & 0x0200) == 0)
            c.master_count = static_cast<u8>(c.master_count + (c.reg[4] & 0x3f));
    } else {
        // Noise mux. MAME's bitswap<8>(x,0,1,2,3,4,5,6,7) is bit reversal.
        const u8 x = static_cast<u8>((c.noise_state >> 7) & 0xff);
        static const u8 reverse4[16] = {
            0x0,0x8,0x4,0xc,0x2,0xa,0x6,0xe,
            0x1,0x9,0x5,0xd,0x3,0xb,0x7,0xf
        };
        const u8 reversed = static_cast<u8>((reverse4[x & 0x0f] << 4) | reverse4[x >> 4]);
        c.master_count = static_cast<u8>(c.master_count + (reversed & c.reg[7]));
    }

    c.a_count = static_cast<u8>(c.a_count + 1);
    if (c.a_count == 0) {
        c.a_state = !c.a_state;
        c.a_count = static_cast<u8>(~c.reg[1]);
    }
    c.b_count = static_cast<u8>(c.b_count + 1);
    if (c.b_count == 0) {
        c.b_state = !c.b_state;
        c.b_count = static_cast<u8>(~c.reg[2]);
    }
    c.c_count = static_cast<u8>(c.c_count + 1);
    if (c.c_count == 0) {
        c.c_state = !c.c_state;
        c.c_count = static_cast<u8>(~c.reg[3]);
    }
}

s16 AstrocadeAudio::routedChipSample(const AstrocadeChipState& c) {
    // MAME's Astrocade stream is 0..1 (chip output / 60) and Professor
    // Pac-Man routes chip 0 exclusively left and chip 1 exclusively right at
    // gain 0.35.  Keep that stereo topology in the deterministic source PCM.
    const int level = chipOutput(c); // 0..60
    const long scaled = static_cast<long>(level) * 32767L * 35L;
    return static_cast<s16>((scaled + 3000L) / 6000L);
}

void AstrocadeAudio::appendCapturedFrame(s16 left, s16 right) {
    if (ring_count_ >= MaxCapturedFrames) {
        const std::size_t drop = 4096;
        ring_start_ += drop;
        if (ring_start_ >= MaxCapturedFrames) ring_start_ -= MaxCapturedFrames;
        ring_count_ -= drop;
        captured_base_ += drop;
    }
    std::size_t framePos = ring_start_ + ring_count_;
    if (framePos >= MaxCapturedFrames) framePos -= MaxCapturedFrames;
    sample_ring_[framePos * 2] = left;
    sample_ring_[framePos * 2 + 1] = right;
    ++ring_count_;
    cache_valid_ = false;
}

void AstrocadeAudio::emitPcmSample() {
    appendCapturedFrame(routedChipSample(chip_[0]), routedChipSample(chip_[1]));
    ++samples_generated_;
}

void AstrocadeAudio::tick(int cpuCycles) {
    if (cpuCycles <= 0) return;
    for (int i = 0; i < cpuCycles; ++i) {
        // Audio stream sample represents the level during this source clock.
        pcm_phase_ += ProfessorPacTiming::AudioSampleRateHz * ProfessorPacTiming::MasterTicksPerCpuTState;
        if (pcm_phase_ >= ProfessorPacTiming::CrystalHz) {
            pcm_phase_ -= ProfessorPacTiming::CrystalHz;
            emitPcmSample();
        }
        clockOne(chip_[0]);
        clockOne(chip_[1]);
    }
}

void AstrocadeAudio::copyCapturedSamples(std::vector<s16>& out) const {
    out.clear();
    out.reserve(ring_count_ * 2);
    for (std::size_t i = 0; i < ring_count_; ++i) {
        std::size_t framePos = ring_start_ + i;
        if (framePos >= MaxCapturedFrames) framePos -= MaxCapturedFrames;
        out.push_back(sample_ring_[framePos * 2]);
        out.push_back(sample_ring_[framePos * 2 + 1]);
    }
}

const std::vector<s16>& AstrocadeAudio::pendingSamples() const {
    if (!cache_valid_) {
        copyCapturedSamples(linear_cache_);
        cache_valid_ = true;
    }
    return linear_cache_;
}

void AstrocadeAudio::clearSamples() {
    ring_start_ = ring_count_ = 0;
    linear_cache_.clear();
    cache_valid_ = true;
    captured_base_ = samples_generated_;
}

void AstrocadeAudio::copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const {
    out.clear();
    const u64 oldest = captured_base_;
    const u64 newest = captured_base_ + static_cast<u64>(ring_count_);
    u64 start = std::max(oldest, std::min(absoluteIndex, newest));
    const std::size_t off = static_cast<std::size_t>(start - oldest);
    out.reserve((ring_count_ - off) * 2);
    for (std::size_t i = off; i < ring_count_; ++i) {
        std::size_t framePos = ring_start_ + i;
        if (framePos >= MaxCapturedFrames) framePos -= MaxCapturedFrames;
        out.push_back(sample_ring_[framePos * 2]);
        out.push_back(sample_ring_[framePos * 2 + 1]);
    }
    nextIndex = newest;
}

} // namespace board_professorpacman

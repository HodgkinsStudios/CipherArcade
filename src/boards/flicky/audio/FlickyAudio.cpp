#include "FlickyAudio.h"
#include <algorithm>
namespace board_flicky {
namespace {
const u64 kInternalSampleRate = 192000ULL;
const u64 kPsgTickDenominator = 16ULL * kInternalSampleRate;
// MAME-compatible 2 dB/step SN76489A table. Four channels share the signed
// 16-bit headroom, matching the chip model used by the System 1 reference.
const int kVolume[16] = {
    8191, 6506, 5168, 4105, 3261, 2590, 2057, 1634,
    1298, 1031, 819, 651, 517, 411, 326, 0
};
}

FlickyAudio::PSG::PSG()
    : clock(0), last_register(0), rng(0x10000), tick_phase(0) {
    reg.fill(0);
    volume.fill(0);             // TI SN76489A powers up at maximum volume.
    period.fill(0);
    count.fill(0);
    output.fill(0);
    period[0] = period[1] = period[2] = 0x400; // TI zero-period behavior.
    output[3] = u8(rng & 1U);
}

FlickyAudio::FlickyAudio()
    : sample_phase_(0), board_cycle_(0), samples_generated_(0), sample_base_(0),
      ring_(192000), ring_start_(0), ring_count_(0) {
    sn1_.clock = 2000000;
    sn2_.clock = 4000000;
    reset();
}

void FlickyAudio::reset() {
    const int c1 = sn1_.clock ? sn1_.clock : 2000000;
    const int c2 = sn2_.clock ? sn2_.clock : 4000000;
    sn1_ = PSG(); sn2_ = PSG();
    sn1_.clock = c1; sn2_.clock = c2;
    sample_phase_ = 0;
    board_cycle_ = 0;
    samples_generated_ = 0;
    sample_base_ = 0;
    ring_start_ = ring_count_ = 0;
}

void FlickyAudio::writePSG(PSG& p, u8 data) {
    int r;
    if (data & 0x80) {
        r = (data & 0x70) >> 4;
        p.last_register = u8(r);
        p.reg[r] = u16((p.reg[r] & 0x3f0) | (data & 0x0f));
    } else {
        r = p.last_register;
    }

    const int channel = r >> 1;
    switch (r) {
        case 0: case 2: case 4: {
            if (!(data & 0x80))
                p.reg[r] = u16((p.reg[r] & 0x00f) | ((u16(data & 0x3f)) << 4));
            p.period[channel] = p.reg[r] ? int(p.reg[r]) : 0x400;
            if (r == 4 && (p.reg[6] & 3) == 3)
                p.period[3] = p.period[2] << 1;
            break;
        }
        case 1: case 3: case 5: case 7:
            p.volume[channel] = data & 0x0f;
            if (!(data & 0x80))
                p.reg[r] = u16((p.reg[r] & 0x3f0) | (data & 0x0f));
            break;
        case 6: {
            if (!(data & 0x80))
                p.reg[6] = u16((p.reg[6] & 0x3f0) | (data & 0x0f));
            const int n = p.reg[6] & 7;
            p.period[3] = ((n & 3) == 3) ? (p.period[2] << 1) : (1 << (5 + (n & 3)));
            p.rng = 0x10000; // SN76489A feedback mask/reset value.
            break;
        }
    }
}

void FlickyAudio::writeSN1(u8 d) { writePSG(sn1_, d); }
void FlickyAudio::writeSN2(u8 d) { writePSG(sn2_, d); }

void FlickyAudio::clockPSG(PSG& p) {
    for (int i = 0; i < 3; ++i) {
        if (--p.count[i] <= 0) {
            p.output[i] ^= 1;
            p.count[i] = std::max(1, p.period[i]);
        }
    }

    if (--p.count[3] <= 0) {
        const bool tap1 = (p.rng & 0x04U) != 0;
        const bool tap2 = (p.rng & 0x08U) != 0;
        const bool white = (p.reg[6] & 0x04U) != 0;
        if (tap1 != (tap2 && white)) p.rng = (p.rng >> 1) | 0x10000U;
        else                         p.rng >>= 1;
        p.output[3] = u8(p.rng & 1U);
        p.count[3] = std::max(1, p.period[3]);
    }
}

int FlickyAudio::renderPSG(PSG& p) {
    // The SN76489A's internal counter clock is input_clock / 16. Advance the
    // chip with an exact fixed-point ratio to the deterministic 192 kHz stream.
    p.tick_phase += u64(p.clock);
    while (p.tick_phase >= kPsgTickDenominator) {
        p.tick_phase -= kPsgTickDenominator;
        clockPSG(p);
    }

    int out = 0;
    for (int i = 0; i < 4; ++i)
        if (p.output[i]) out += kVolume[p.volume[i] & 15];
    return out;
}

void FlickyAudio::append(s16 s) {
    if (ring_.empty()) return;
    if (ring_count_ < ring_.size()) {
        ring_[(ring_start_ + ring_count_) % ring_.size()] = s;
        ++ring_count_;
    } else {
        ring_[ring_start_] = s;
        ring_start_ = (ring_start_ + 1) % ring_.size();
        ++sample_base_;
    }
    ++samples_generated_;
}

void FlickyAudio::tickBoardCycles(int cycles) {
    if (cycles <= 0) return;
    board_cycle_ += u64(cycles);
    sample_phase_ += u64(cycles) * kInternalSampleRate;
    while (sample_phase_ >= 4000000ULL) {
        sample_phase_ -= 4000000ULL;
        const int a = renderPSG(sn1_);
        const int b = renderPSG(sn2_);
        // System 1 routes the 2 MHz PSG at ~40% and the 4 MHz PSG at ~60%.
        const int mixed = (2 * a + 3 * b) / 5;
        append(s16(std::max(-32768, std::min(32767, mixed))));
    }
}

void FlickyAudio::advanceToBoardCycle(u64 target) {
    if (target <= board_cycle_) return;
    const u64 delta = target - board_cycle_;
    // Emulator scheduling advances in small increments, but keep this robust
    // for headless tools that may jump a long way at once.
    u64 left = delta;
    while (left) {
        const int chunk = left > 0x3fffffffULL ? 0x3fffffff : int(left);
        tickBoardCycles(chunk);
        left -= u64(chunk);
    }
}

void FlickyAudio::copySamplesSince(u64 pos, std::vector<s16>& out, u64& next) const {
    out.clear();
    const u64 oldest = sample_base_, newest = sample_base_ + ring_count_;
    if (pos < oldest) pos = oldest;
    if (pos > newest) pos = newest;
    out.reserve(std::size_t(newest - pos));
    for (u64 i = pos; i < newest; ++i) {
        const std::size_t off = std::size_t(i - oldest);
        out.push_back(ring_[(ring_start_ + off) % ring_.size()]);
    }
    next = newest;
}
} // namespace board_flicky

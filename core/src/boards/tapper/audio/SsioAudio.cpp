#include "SsioAudio.h"
#include <algorithm>
#include <cmath>

namespace board_tapper {
namespace {
constexpr double kAyClock = 2000000.0;
constexpr double kCaptureRate = 192000.0;
constexpr int kRingFrames = 192000;

// AY-3-8910 relative output levels derived from the same measured/resistor
// model used by MAME's AY implementation, normalized to level 15 after
// subtracting level 0.  This preserves the real non-log-uniform level spacing
// while the cabinet/host AC coupling removes the static DC component.
constexpr double kAmplitude[16] = {
    0.0000000000, 0.0135736223, 0.0176721370, 0.0230688584,
    0.0314236304, 0.0435867773, 0.0584944682, 0.0951818062,
    0.1174362154, 0.1923715191, 0.2663003681, 0.3536675540,
    0.4725390694, 0.5986623532, 0.7924840311, 1.0000000000
};

inline s16 clampPcm(double value) {
    const int v = static_cast<int>(std::lround(value));
    return static_cast<s16>(std::max(-32768, std::min(32767, v)));
}
}

SsioAudio::SsioAudio()
    : modulationPromReady_(false), mute_(false), sampleClockAccumulator_(0),
      dcPrevInput_{0.0, 0.0}, dcPrevOutput_{0.0, 0.0}, generated_(0), base_(0),
      ringStart_(0), ringCount_(0) {
    for (int i = 0; i < 16; ++i)
        dutyGain_[static_cast<std::size_t>(i)] = (15 - i) / 15.0;
    reset();
}

void SsioAudio::reset() {
    for (auto& ay : ay_) {
        ay = Ay();
        // MAME/real AY reset starts tone output low; phase 0.5 makes the first
        // half-period low in this phase-based representation.
        ay.tonePhase[0] = ay.tonePhase[1] = ay.tonePhase[2] = 0.5;
        ay.lfsr = 1;
    }
    duty_ = {};
    mute_ = false;
    sampleClockAccumulator_ = 0;
    dcPrevInput_[0] = dcPrevInput_[1] = 0.0;
    dcPrevOutput_[0] = dcPrevOutput_[1] = 0.0;
    generated_ = 0;
    base_ = 0;
    ring_.assign(kRingFrames, StereoFrame{0, 0});
    ringStart_ = 0;
    ringCount_ = 0;

    // Once installed, the board PROM is immutable hardware.  Resetting either
    // CPU must never replace the PROM-derived modulation curve.
    if (!modulationPromReady_) {
        for (int i = 0; i < 16; ++i)
            dutyGain_[static_cast<std::size_t>(i)] = (15 - i) / 15.0;
    }
}

void SsioAudio::setModulationProm(const std::vector<u8>& prom) {
    if (prom.size() < 32) return;

    for (int vol = 0; vol < 16; ++vol) {
        int remaining = vol;
        int current = 0;
        int previous = 1;
        int clock = 0;
        for (; clock < 160 && remaining; ++clock) {
            current = prom[static_cast<std::size_t>(clock / 8)] & (0x80 >> (clock % 8));
            if (!current && previous) --remaining;
            previous = current;
        }
        dutyGain_[static_cast<std::size_t>(15 - vol)] = clock / 160.0;
    }
    modulationPromReady_ = true;
}

void SsioAudio::ayAddress(int chip, u8 value) {
    Ay& ay = ay_[chip & 1];
    // AY-3-8910 register selection is only active when A7..A4 match the
    // standard 0000 factory mask.  An invalid upper nibble makes subsequent
    // data reads/writes high-impedance/ignored until a valid address is latched.
    ay.active = (value >> 4) == 0;
    if (ay.active) ay.sel = value & 15;
}

void SsioAudio::resetEnvelope(Ay& ay) {
    const u8 shape = ay.r[13] & 0x0f;
    ay.envAttackMask = (shape & 0x04) ? 15 : 0;
    if ((shape & 0x08) == 0) {
        // AY hardware maps Continue=0 to the equivalent one-shot shape.
        ay.envHold = true;
        ay.envAlternate = ay.envAttackMask != 0;
    } else {
        ay.envHold = (shape & 0x01) != 0;
        ay.envAlternate = (shape & 0x02) != 0;
    }
    ay.envStep = 15;
    ay.envHolding = false;
    ay.envPhase = 0.0;
}

void SsioAudio::updatePort(int chip, int reg, u8 data) {
    Ay& ay = ay_[chip & 1];
    if (reg == 14) {
        // Port A only drives the SSIO modulation counters while configured as output.
        if (ay.r[7] & 0x40) {
            duty_[chip & 1][0] = data & 15;
            duty_[chip & 1][1] = data >> 4;
        }
    } else if (reg == 15) {
        if (ay.r[7] & 0x80) {
            duty_[chip & 1][2] = data & 15;
            if ((chip & 1) == 1) mute_ = (data & 0x80) != 0;
        }
    }
}

void SsioAudio::updatePortDirections(int chip, u8 oldEnable, u8 newEnable) {
    Ay& ay = ay_[chip & 1];
    if ((oldEnable ^ newEnable) & 0x40) {
        if (newEnable & 0x40) updatePort(chip, 14, ay.r[14]);
    }
    if ((oldEnable ^ newEnable) & 0x80) {
        if (newEnable & 0x80) updatePort(chip, 15, ay.r[15]);
    }
}

void SsioAudio::ayData(int chip, u8 value) {
    Ay& ay = ay_[chip & 1];
    if (!ay.active) return;
    const int reg = ay.sel;
    const u8 oldEnable = ay.r[7];
    ay.r[static_cast<std::size_t>(reg)] = value;
    if (reg == 7) updatePortDirections(chip & 1, oldEnable, value);
    if (reg == 13) resetEnvelope(ay);
    if (reg >= 14) updatePort(chip & 1, reg, value);
}

u8 SsioAudio::ayRead(int chip) const {
    const Ay& ay = ay_[chip & 1];
    if (!ay.active) return 0xff;
    const int reg = ay.sel & 15;
    // Confirmed AY-3-8910 read masks for otherwise inaccessible bits.
    static const u8 mask[16] = {
        0xff,0x0f,0xff,0x0f,0xff,0x0f,0x1f,0xff,
        0x1f,0x1f,0x1f,0xff,0xff,0x0f,0xff,0xff
    };
    // The SSIO board has no read callbacks on the AY I/O ports.  Real/MAME
    // AY8910 behavior therefore reads the latched register value rather than
    // synthesizing 0xff merely because the port direction is input.
    return ay.r[static_cast<std::size_t>(reg)] & mask[reg];
}

void SsioAudio::advanceEnvelope(Ay& ay) {
    if (ay.envHolding) return;
    int period = ay.r[11] | (ay.r[12] << 8);
    if (!period) period = 1;

    // AY8910's 16-level envelope advances one level at clock/(16*period).
    // A complete 16-step ramp is therefore clock/(256*period).
    ay.envPhase += (kAyClock / (16.0 * period)) / kCaptureRate;
    while (ay.envPhase >= 1.0) {
        ay.envPhase -= 1.0;
        --ay.envStep;
        if (ay.envStep < 0) {
            if (ay.envHold) {
                if (ay.envAlternate) ay.envAttackMask ^= 15;
                ay.envHolding = true;
                ay.envStep = 0;
            } else {
                if (ay.envAlternate) ay.envAttackMask ^= 15;
                ay.envStep &= 15;
            }
        }
    }
}

bool SsioAudio::advanceNoise(Ay& ay) {
    int period = ay.r[6] & 31;
    if (!period) period = 1;
    ay.noisePhase += (kAyClock / (16.0 * period)) / kCaptureRate;
    while (ay.noisePhase >= 1.0) {
        ay.noisePhase -= 1.0;
        // Verified AY-3-8910 polynomial: input = bit0 XOR bit3.
        const u32 feedback = (ay.lfsr ^ (ay.lfsr >> 3)) & 1u;
        ay.lfsr = (ay.lfsr >> 1) | (feedback << 16);
    }
    return (ay.lfsr & 1u) != 0;
}

double SsioAudio::channel(Ay& ay, int channelIndex, int chip, bool noise) {
    int period = ay.r[static_cast<std::size_t>(channelIndex * 2)] |
                 ((ay.r[static_cast<std::size_t>(channelIndex * 2 + 1)] & 15) << 8);
    if (!period) period = 1;

    const double toneFrequency = kAyClock / (16.0 * period);
    ay.tonePhase[channelIndex] += toneFrequency / kCaptureRate;
    ay.tonePhase[channelIndex] -= std::floor(ay.tonePhase[channelIndex]);
    const bool tone = ay.tonePhase[channelIndex] < 0.5;

    const u8 mixer = ay.r[7];
    const bool gate = ((mixer & (1 << channelIndex)) ? true : tone) &&
                      ((mixer & (1 << (channelIndex + 3))) ? true : noise);
    if (!gate) return 0.0;

    int volume = ay.r[static_cast<std::size_t>(8 + channelIndex)] & 15;
    if (ay.r[static_cast<std::size_t>(8 + channelIndex)] & 0x10)
        volume = ay.envStep ^ ay.envAttackMask;

    return kAmplitude[volume & 15] * dutyGain_[duty_[chip & 1][channelIndex]];
}

double SsioAudio::chipSample(int chip) {
    Ay& ay = ay_[chip & 1];
    advanceEnvelope(ay);
    const bool noise = advanceNoise(ay); // one shared noise generator per AY, not per channel
    double sum = 0.0;
    for (int channelIndex = 0; channelIndex < 3; ++channelIndex)
        sum += channel(ay, channelIndex, chip & 1, noise);
    return sum / 3.0;
}

SsioAudio::StereoFrame SsioAudio::sample() {
    double in[2] = {0.0, 0.0};
    if (!mute_) {
        in[0] = chipSample(0);
        in[1] = chipSample(1);
    }

    StereoFrame frame{0, 0};
    s16* out[2] = {&frame.left, &frame.right};
    for (int ch = 0; ch < 2; ++ch) {
        // Cabinet audio is AC-coupled.  Keep the blocker outside the AY model;
        // it removes static PSG bias without feeding host timing back into emulation.
        const double highpass = in[ch] - dcPrevInput_[ch] + 0.995 * dcPrevOutput_[ch];
        dcPrevInput_[ch] = in[ch];
        dcPrevOutput_[ch] = highpass;
        *out[ch] = clampPcm(highpass * 11000.0);
    }
    return frame;
}

void SsioAudio::append(const StereoFrame& value) {
    if (ringCount_ < ring_.size()) {
        ring_[(ringStart_ + ringCount_) % ring_.size()] = value;
        ++ringCount_;
    } else {
        ring_[ringStart_] = value;
        ringStart_ = (ringStart_ + 1) % ring_.size();
        ++base_;
    }
}

void SsioAudio::tickMainCycles(int cycles) {
    // Exact fixed-point clock conversion: no floating-point drift in the
    // 5 MHz -> 192 kHz capture scheduler.
    sampleClockAccumulator_ += static_cast<u64>(cycles) * 192000u;
    while (sampleClockAccumulator_ >= 5000000u) {
        sampleClockAccumulator_ -= 5000000u;
        append(sample());
        ++generated_;
    }
}

void SsioAudio::copyStereoSamplesSince(u64 absoluteFrame, std::vector<s16>& interleaved, u64& nextFrame) const {
    if (absoluteFrame < base_) absoluteFrame = base_;
    const u64 end = base_ + ringCount_;
    if (absoluteFrame > end) absoluteFrame = end;

    interleaved.clear();
    interleaved.reserve(static_cast<std::size_t>((end - absoluteFrame) * 2));
    for (u64 index = absoluteFrame; index < end; ++index) {
        const std::size_t offset = static_cast<std::size_t>(index - base_);
        const StereoFrame& frame = ring_[(ringStart_ + offset) % ring_.size()];
        interleaved.push_back(frame.left);
        interleaved.push_back(frame.right);
    }
    nextFrame = end;
}

void SsioAudio::copySamplesSince(u64 absoluteFrame, std::vector<s16>& out, u64& nextFrame) const {
    if (absoluteFrame < base_) absoluteFrame = base_;
    const u64 end = base_ + ringCount_;
    if (absoluteFrame > end) absoluteFrame = end;

    out.clear();
    out.reserve(static_cast<std::size_t>(end - absoluteFrame));
    for (u64 index = absoluteFrame; index < end; ++index) {
        const std::size_t offset = static_cast<std::size_t>(index - base_);
        const StereoFrame& frame = ring_[(ringStart_ + offset) % ring_.size()];
        out.push_back(static_cast<s16>((static_cast<int>(frame.left) + static_cast<int>(frame.right)) / 2));
    }
    nextFrame = end;
}

} // namespace board_tapper

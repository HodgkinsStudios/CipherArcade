#include "AY8910.h"
#include <algorithm>
#include <cmath>

namespace board_burgertime {
namespace {

// Current MAME AY-3-8910 electrical model parameters based on measured chips.
constexpr double kPullUp = 800000.0;
constexpr double kPullDown = 8000000.0;
constexpr double kLevelResistance[16] = {
    15950.0, 15350.0, 15090.0, 14760.0,
    14275.0, 13620.0, 12890.0, 11370.0,
    10600.0,  8590.0,  7190.0,  5985.0,
     4820.0,  3945.0,  3017.0,  2345.0
};

constexpr u8 kReadMask[16] = {
    0xff,0x0f,0xff,0x0f,0xff,0x0f,0x1f,0xff,
    0x1f,0x1f,0x1f,0xff,0xff,0x0f,0xff,0xff
};

double loadedAmplitude(int level, int loadOhms, bool envelopeActive) {
    level = std::max(0, std::min(15, level));
    const double rl = static_cast<double>(std::max(1, loadOhms));
    const double rx = kLevelResistance[level];

    double rt = 1.0 / kPullDown + 1.0 / rl + 1.0 / rx;
    double rw = 1.0 / rx;

    // Match MAME's measured AY loading model: fixed level zero omits the
    // pull-up leg, while envelope level zero retains it. Both are kept as
    // electrical levels until the BurgerTime coupling network removes DC.
    if (level != 0 || envelopeActive) {
        rt += 1.0 / kPullUp;
        rw += 1.0 / kPullUp;
    }

    const double ratio = rw / rt;
    return std::max(0.0, std::min(1.0, ratio));
}

} // namespace

AY8910::AY8910() {
    rebuildLevelTables();
    reset();
}

void AY8910::setLoadOhms(int a, int b, int c) {
    loadOhms_[0] = std::max(1, a);
    loadOhms_[1] = std::max(1, b);
    loadOhms_[2] = std::max(1, c);
    rebuildLevelTables();
}

void AY8910::rebuildLevelTables() {
    for (int ch = 0; ch < 3; ++ch) {
        for (int level = 0; level < 16; ++level) {
            fixedLevelTable_[ch][level] = loadedAmplitude(level, loadOhms_[ch], false);
            envelopeLevelTable_[ch][level] = loadedAmplitude(level, loadOhms_[ch], true);
        }
    }
}

void AY8910::reset() {
    regs_.fill(0);
    address_ = 0;
    addressActive_ = false;

    toneCount_.fill(0);
    toneState_.fill(false);

    noiseCount_ = 0;
    noisePrescale_ = false;
    noiseLfsr_ = 1; // AY reset seed used by current MAME.

    envCount_ = 0;
    envStep_ = 0;
    envAttack_ = 0;
    envHold_ = true;
    envAlternate_ = false;
    envHolding_ = false;
    envLevel_ = 0;

    psgTickAcc_ = 0;
}

void AY8910::writeAddress(u8 v) {
    // The common AY part only responds when the upper four address bits match
    // its factory-programmed 0000 select code. A mismatched address makes the
    // following data access inactive/high-impedance.
    addressActive_ = (v >> 4) == 0;
    if (addressActive_) address_ = v & 0x0f;
}

void AY8910::writeData(u8 v) {
    if (!addressActive_) return;

    // Hardware stores the full register byte; inaccessible/unused bits are
    // masked by the individual functional blocks and on readback.
    regs_[address_] = v;
    if (address_ == 13) setEnvelopeShape(v & 0x0f);
}

u8 AY8910::readData() const {
    if (!addressActive_) return 0xff;
    return regs_[address_] & kReadMask[address_];
}

void AY8910::setEnvelopeShape(u8 shape) {
    // AY envelope mapping. Crucially, writing shape restarts step/hold state
    // but does NOT reset the envelope period counter.
    envAttack_ = (shape & 0x04) ? 0x0f : 0x00;
    if ((shape & 0x08) == 0) {
        envHold_ = true;
        envAlternate_ = (envAttack_ != 0);
    } else {
        envHold_ = (shape & 0x01) != 0;
        envAlternate_ = (shape & 0x02) != 0;
    }
    envStep_ = 0x0f;
    envHolding_ = false;
    envLevel_ = envStep_ ^ envAttack_;
}

void AY8910::clockEnvelope() {
    if (envHolding_) return;

    --envStep_;
    if (envStep_ < 0) {
        if (envHold_) {
            if (envAlternate_) envAttack_ ^= 0x0f;
            envHolding_ = true;
            envStep_ = 0;
        } else {
            if (envAlternate_ && (envStep_ & 0x10)) envAttack_ ^= 0x0f;
            envStep_ &= 0x0f;
        }
    }
    envLevel_ = (envStep_ ^ envAttack_) & 0x0f;
}

void AY8910::clockPsgTick() {
    // Tone: period 0 == period 1. Preserve count remainder and process every
    // expiry if software shortens the period below the current count.
    for (int ch = 0; ch < 3; ++ch) {
        u32 period = static_cast<u32>(regs_[ch * 2]) |
                     (static_cast<u32>(regs_[ch * 2 + 1] & 0x0f) << 8);
        if (period == 0) period = 1;

        ++toneCount_[ch];
        while (toneCount_[ch] >= period) {
            toneCount_[ch] -= period;
            toneState_[ch] = !toneState_[ch];
        }
    }

    // Noise: 5-bit period counter drives a divide-by-two prescaler. The LFSR
    // advances when that prescaler falls low. Period zero behaves as period 1.
    const u32 noisePeriod = static_cast<u32>(regs_[6] & 0x1f);
    ++noiseCount_;
    if (noisePeriod == 0 || noiseCount_ >= noisePeriod) {
        noiseCount_ = 0;
        noisePrescale_ = !noisePrescale_;
        if (!noisePrescale_) {
            const u32 feedback = ((noiseLfsr_ >> 0) ^ (noiseLfsr_ >> 3)) & 1u;
            noiseLfsr_ = (noiseLfsr_ >> 1) | (feedback << 16);
        }
    }

    // AY envelope counter runs in this same clock/8 domain with a ×2 step
    // period. Register period zero is the documented special case: it clocks
    // every PSG tick, i.e. half the duration of period one.
    const u32 ep = static_cast<u32>(regs_[11]) | (static_cast<u32>(regs_[12]) << 8);
    const u32 threshold = ep * 2u;
    ++envCount_;
    if (threshold == 0 || envCount_ >= threshold) {
        envCount_ = 0;
        clockEnvelope();
    }
}

double AY8910::channelLevel(int ch, bool gate) const {
    const u8 vr = regs_[8 + ch];
    const bool envelope = (vr & 0x10) != 0;

    // When the tone/noise gate is false the DAC receives volume code zero.
    // In envelope mode AY code zero still has the measured DC offset; fixed
    // volume zero is true off. This distinction matters before coupling caps.
    const int level = gate ? (envelope ? envLevel_ : (vr & 0x0f)) : 0;
    return envelope ? envelopeLevelTable_[ch][level] : fixedLevelTable_[ch][level];
}

std::array<double,3> AY8910::sampleChannels() {
    psgTickAcc_ += ClockHz;
    const u64 tickThreshold = static_cast<u64>(SampleRate) * 8u;
    while (psgTickAcc_ >= tickThreshold) {
        psgTickAcc_ -= tickThreshold;
        clockPsgTick();
    }

    std::array<double,3> out{{0.0,0.0,0.0}};
    const bool noiseState = (noiseLfsr_ & 1u) != 0;
    for (int ch = 0; ch < 3; ++ch) {
        const bool toneDisabled = (regs_[7] & (1u << ch)) != 0;
        const bool noiseDisabled = (regs_[7] & (1u << (ch + 3))) != 0;
        const bool gate = (toneDisabled || toneState_[ch]) &&
                          (noiseDisabled || noiseState);
        out[ch] = channelLevel(ch, gate);
    }
    return out;
}

} // namespace board_burgertime

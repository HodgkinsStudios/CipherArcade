#include "BurgerTimeAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <cmath>

namespace board_burgertime {
namespace {
constexpr double kPi = 3.1415926535897932384626433832795;

// Component values from BurgerTime schematics / current MAME btime discrete model.
constexpr double kBandR1 = 5000.0;       // MAME BTIME_R51 (intentional calibrated value)
constexpr double kBandR3 = 10000.0;      // BTIME_R50
constexpr double kBandRf = 47000.0;      // BTIME_R49, measured PCB ~47.4k
constexpr double kBandC1 = 0.068e-6;
constexpr double kBandC2 = 0.068e-6;
constexpr double kOpAmpPositiveRail = 5.0 - 1.5; // MAME generic op-amp +rail offset
constexpr double kOpAmpNegativeRail = -5.0;

constexpr double kMixerInputR = 100000.0;
constexpr double kMixerFeedbackR = 10000.0;
constexpr double kMixerFeedbackC = 150e-12;

constexpr double kCouplingR1 = 10000.0;
constexpr double kCouplingC1 = 10e-6;
constexpr double kSpeakerR = 3.0;
constexpr double kSpeakerC = 100e-6;

// MAME discrete input stream converts normalized sound samples by 32768,
// then BurgerTime applies 5/32767 to obtain circuit volts.
constexpr double kAyToVolts = 5.0 * 32768.0 / 32767.0;
constexpr double kDiscreteOutputGain = (32767.0 / 5.0) * 35.0;
}

BurgerTimeAudio::BurgerTimeAudio() : ring_(RingCapacity, 0) {
    ay1_.setLoadOhms(5000, 5000, 5000);
    ay2_.setLoadOhms(1000, 5000, 5000);
    configureAnalogNetwork();
    reset();
}

double BurgerTimeAudio::rcChargeExponent(double resistance, double capacitance) {
    const double rc = resistance * capacitance;
    if (rc <= 0.0) return 1.0;
    return 1.0 - std::exp(-1.0 / (static_cast<double>(SampleRate) * rc));
}

void BurgerTimeAudio::configureAnalogNetwork() {
    // Exact coefficient construction used by MAME's BAND_PASS_1M discrete op-amp block.
    const double rTotal = 1.0 / (1.0 / kBandR1 + 1.0 / kBandR3);
    const double fc = 1.0 / (2.0 * kPi * std::sqrt(rTotal * kBandRf * kBandC1 * kBandC2));
    const double damping = (kBandC1 + kBandC2) /
                           std::sqrt((kBandRf / rTotal) * kBandC1 * kBandC2);
    const double gain = -(kBandRf / rTotal) * kBandC2 / (kBandC1 + kBandC2);

    const double twoOverT = 2.0 * static_cast<double>(SampleRate);
    const double wc = 2.0 * static_cast<double>(SampleRate) *
                      std::tan(kPi * fc / static_cast<double>(SampleRate));
    const double den = twoOverT * twoOverT + damping * wc * twoOverT + wc * wc;

    bandA1_ = 2.0 * (-twoOverT * twoOverT + wc * wc) / den;
    bandA2_ = (twoOverT * twoOverT - damping * wc * twoOverT + wc * wc) / den;
    bandB0_ = (damping * wc * twoOverT / den) * gain;
    bandB1_ = 0.0;
    bandB2_ = -bandB0_;

    mixerExponent_ = rcChargeExponent(kMixerFeedbackR, kMixerFeedbackC);
    couplingExponent1_ = rcChargeExponent(kCouplingR1, kCouplingC1);
    couplingExponent2_ = rcChargeExponent(kSpeakerR, kSpeakerC);
}

void BurgerTimeAudio::reset() {
    ay1_.reset();
    ay2_.reset();
    std::fill(ring_.begin(), ring_.end(), 0);
    produced_ = 0;
    sampleAcc_ = 0;

    bandX1_ = bandX2_ = bandY1_ = bandY2_ = 0.0;
    mixerCapF_ = 0.0;
    couplingCap1_ = 0.0;
    couplingCap2_ = 0.0;
}

double BurgerTimeAudio::processAy2aBandPass(double volts) {
    // MAME first Millman-combines the input against R1/R3 before the active filter.
    const double rTotal = 1.0 / (1.0 / kBandR1 + 1.0 / kBandR3);
    const double v = volts * (rTotal / kBandR1);

    double out = -bandA1_ * bandY1_ - bandA2_ * bandY2_ +
                 bandB0_ * v + bandB1_ * bandX1_ + bandB2_ * bandX2_;

    bandX2_ = bandX1_;
    bandX1_ = v;
    bandY2_ = bandY1_;

    // Generic MAME op-amp model cannot swing closer than 1.5 V to +V and
    // clips at the configured negative rail. This clipping is intentional.
    out = std::max(kOpAmpNegativeRail, std::min(kOpAmpPositiveRail, out));
    bandY1_ = out;
    return out;
}

double BurgerTimeAudio::crFilter(double input, double& capacitorVoltage, double exponent) {
    const double out = input - capacitorVoltage;
    capacitorVoltage += out * exponent;
    return out;
}

void BurgerTimeAudio::emit() {
    const std::array<double,3> ay1 = ay1_.sampleChannels();
    const std::array<double,3> ay2 = ay2_.sampleChannels();

    const double a1 = ay1[0] * kAyToVolts;
    const double b1 = ay1[1] * kAyToVolts;
    const double c1 = ay1[2] * kAyToVolts;
    const double a2 = ay2[0] * kAyToVolts;
    const double b2 = ay2[1] * kAyToVolts;
    const double c2 = ay2[2] * kAyToVolts;

    // Direct node: AY1 A/B/C + AY2 B/C, averaged by the 0.2 discrete multiplier.
    const double direct = (a1 + b1 + c1 + b2 + c2) * 0.2;

    // AY2-A alone passes through the measured/calibrated active band-pass path.
    const double filtered = processAy2aBandPass(a2);

    // Two 100k inputs into a 10k-feedback inverting op-amp mixer.
    const double mixerCurrent = (0.0 - direct) / kMixerInputR +
                                (0.0 - filtered) / kMixerInputR;
    const double mixerRaw = mixerCurrent * kMixerFeedbackR;

    // MAME's mixer cF is a one-pole RC charge equation using Rf * 150 pF.
    mixerCapF_ += (mixerRaw - mixerCapF_) * mixerExponent_;
    double node = mixerCapF_;

    // Exact CR coupling equations used by the discrete core.
    node = crFilter(node, couplingCap1_, couplingExponent1_);
    node = crFilter(node, couplingCap2_, couplingExponent2_);

    s64 pcm = static_cast<s64>(std::llround(node * kDiscreteOutputGain));
    pcm = std::max<s64>(-32768, std::min<s64>(32767, pcm));
    ring_[static_cast<std::size_t>(produced_ % RingCapacity)] = static_cast<s16>(pcm);
    ++produced_;
}

void BurgerTimeAudio::tickMainCycles(int cycles) {
    sampleAcc_ += static_cast<u64>(cycles) * SampleRate;
    while (sampleAcc_ >= static_cast<u64>(BurgerTimeTiming::MainClockHz)) {
        sampleAcc_ -= static_cast<u64>(BurgerTimeTiming::MainClockHz);
        emit();
    }
}

void BurgerTimeAudio::copySamplesSince(u64& cursor, std::vector<s16>& out) const {
    const u64 base = produced_ > RingCapacity ? produced_ - RingCapacity : 0;
    if (cursor < base) cursor = base;
    if (cursor > produced_) cursor = produced_;

    const std::size_t count = static_cast<std::size_t>(produced_ - cursor);
    out.resize(count);
    if (count != 0) {
        const std::size_t firstIndex = static_cast<std::size_t>(cursor % RingCapacity);
        const std::size_t firstCount = std::min(count, RingCapacity - firstIndex);
        std::copy(ring_.begin() + firstIndex, ring_.begin() + firstIndex + firstCount, out.begin());
        if (firstCount < count) {
            std::copy(ring_.begin(), ring_.begin() + (count - firstCount), out.begin() + firstCount);
        }
    }
    cursor = produced_;
}

} // namespace board_burgertime

#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"
#include "AY8910.h"
#include <vector>

namespace board_burgertime {

class BurgerTimeAudio {
public:
    static constexpr int SampleRate = AY8910::SampleRate;
    static constexpr std::size_t RingCapacity = static_cast<std::size_t>(SampleRate) * 2u;

    BurgerTimeAudio();
    void reset();
    AY8910& ay1() { return ay1_; }
    AY8910& ay2() { return ay2_; }
    void tickMainCycles(int cycles);
    void copySamplesSince(u64& cursor, std::vector<s16>& out) const;
    void copySamplesSince(u64 cursor, std::vector<s16>& out, u64& next) const {
        next = cursor;
        copySamplesSince(next, out);
    }
    u64 sampleCount() const { return produced_; }

private:
    AY8910 ay1_, ay2_;
    mutable std::vector<s16> ring_;
    u64 produced_ = 0;
    u64 sampleAcc_ = 0;

    // BurgerTime AY2-A active op-amp band-pass (MAME DISC_OP_AMP_FILTER_IS_BAND_PASS_1M).
    double bandX1_ = 0.0;
    double bandX2_ = 0.0;
    double bandY1_ = 0.0;
    double bandY2_ = 0.0;
    double bandA1_ = 0.0;
    double bandA2_ = 0.0;
    double bandB0_ = 0.0;
    double bandB1_ = 0.0;
    double bandB2_ = 0.0;

    // Discrete mixer feedback capacitor followed by the two CR coupling stages.
    double mixerCapF_ = 0.0;
    double couplingCap1_ = 0.0;
    double couplingCap2_ = 0.0;
    double mixerExponent_ = 0.0;
    double couplingExponent1_ = 0.0;
    double couplingExponent2_ = 0.0;

    void configureAnalogNetwork();
    void emit();
    double processAy2aBandPass(double volts);
    static double rcChargeExponent(double resistance, double capacitance);
    static double crFilter(double input, double& capacitorVoltage, double exponent);
};

} // namespace board_burgertime

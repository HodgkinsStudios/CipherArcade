#pragma once
// Created by Jacob Hodgkins
#include "../core/Types.h"
#include "../core/Timing.h"
#include <array>

namespace board_burgertime {

// GI AY-3-8910A core used by BurgerTime. State advances in the chip's native
// PSG domain (input clock / 8) and is sampled into the deterministic 192 kHz
// machine-audio stream. Tone/noise/envelope state follows the measured/current
// MAME AY implementation, including dynamic-period counter behaviour.
class AY8910 {
public:
    static constexpr int ClockHz = BurgerTimeTiming::AyClockHz;
    static constexpr int SampleRate = 192000;

    AY8910();
    void reset();
    void writeAddress(u8 v);
    void writeData(u8 v);
    u8 readData() const;
    u8 portA() const { return regs_[14]; }

    // BurgerTime presents different resistor loads to individual AY outputs.
    // AY1: 5k/5k/5k. AY2: 1k/5k/5k.
    void setLoadOhms(int a, int b, int c);

    // Instantaneous loaded output of channels A/B/C as the measured electrical
    // ratio used by MAME (nominal 0..1). Keeping this as double avoids an
    // unnecessary intermediate PCM quantization before the analog network.
    std::array<double,3> sampleChannels();

private:
    std::array<u8,16> regs_{};
    u8 address_ = 0;
    bool addressActive_ = false;

    std::array<u32,3> toneCount_{};
    std::array<bool,3> toneState_{{false,false,false}};

    u32 noiseCount_ = 0;
    bool noisePrescale_ = false;
    u32 noiseLfsr_ = 1;

    u32 envCount_ = 0;
    int envStep_ = 0;
    int envAttack_ = 0;
    bool envHold_ = true;
    bool envAlternate_ = false;
    bool envHolding_ = true;
    int envLevel_ = 0;

    // Converts 192 kHz sample cadence to exact AY internal ticks. One internal
    // tick is eight chip clocks: 187.5 kHz on BurgerTime.
    u64 psgTickAcc_ = 0;

    std::array<int,3> loadOhms_{{5000,5000,5000}};
    std::array<std::array<double,16>,3> fixedLevelTable_{};
    std::array<std::array<double,16>,3> envelopeLevelTable_{};

    void clockPsgTick();
    void clockEnvelope();
    void setEnvelopeShape(u8 shape);
    void rebuildLevelTables();
    double channelLevel(int ch, bool gate) const;
};

} // namespace board_burgertime

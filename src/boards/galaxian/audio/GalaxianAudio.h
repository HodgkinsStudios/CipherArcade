// Created by Jacob Hodgkins.
#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_galaxian {

class GalaxianAudio {
public:
    // The board's sound clock divides cleanly into 192 kHz: 1.536 MHz / 192 kHz = 8.
    // Keeping this rate lets the 74393 pitch chain and the analog stages be stepped
    // with substantially more temporal resolution than a conventional 44.1/48 kHz mix.
    static const int SampleRate = 192000;

    GalaxianAudio();
    void reset();
    void tick(int cpuTStates);
    void writeLfoBit(int bit, u8 value);
    void writeSoundBit(int bit, u8 value);
    void writePitch(u8 value);

    u64 samplesGenerated() const { return sample_counter_; }
    void copySamplesSince(u64 cursor, std::vector<s16>& out, u64& nextCursor) const;

private:
    static constexpr std::size_t RingSize = 1u << 18;

    struct Astable555 {
        double cap = 0.0;
        bool high = true;
    };

    struct Biquad {
        double a1 = 0.0, a2 = 0.0;
        double b0 = 0.0, b1 = 0.0, b2 = 0.0;
        double x1 = 0.0, x2 = 0.0;
        double y1 = 0.0, y2 = 0.0;
    };

    s16 synthSample();
    static s16 clip(int v);
    static double parallel2(double a, double b);
    static double parallel3(double a, double b, double c);
    static double rcCharge(double rc);
    static double rcChargeDt(double rc, double dt);

    void buildDacTable();
    void buildHitFilter();
    void clockNoiseLfsr();
    double stepSampledNoise();
    double stepBackgroundControl();
    double stepAstable(Astable555& osc, bool enabled, double r1, double r2,
                       double c, double controlVoltage, double highVoltage,
                       bool energyOutput);
    void stepPitch(double& qa, double& qc, double& qd);
    double stepRcDisc5(double input, bool enabled, double r, double c, double& cap);
    double stepHit(double sampledNoise);
    double stepFire(double sampledNoise);
    double stepBackground(double controlVoltage);
    double mixPre(double qa, double qc, double qd, double background) const;
    double mixFinal(double pre, double hit, double fire);

    std::array<u8, 4> lfo_bits_{};
    std::array<u8, 8> sound_bits_{};
    u8 pitch_ = 0;
    int cycle_accum_ = 0;
    u64 sample_counter_ = 0;
    std::vector<s16> ring_;

    // 4-bit LFO DAC feeding the background constant-current 555.
    std::array<double, 16> bg_dac_{};
    double bg_cc_cap_ = 0.0;
    bool bg_cc_high_ = true;
    std::array<Astable555, 3> bg_555_{};
    double bg_mix_cap_ = 0.0;

    // Cascaded LS164/74393 pitch path.  At 192 kHz exactly eight 1.536 MHz
    // source clocks occur per generated audio sample.
    int note_count1_ = 0;
    int note_count2_ = 0;

    // 17-bit pseudo-random hardware source plus the 7.92 kHz sample latch.
    u32 noise_lfsr_ = 0;
    int noise_f0_ = 0;
    double noise_clock_phase_ = 0.0;
    double noise_latch_phase_ = 0.0;
    double sampled_noise_ = 0.0;

    // HIT chain: diode R/C discharge followed by the original op-amp band-pass.
    double hit_rc_cap_ = 0.0;
    Biquad hit_filter_{};

    // FIRE chain: inverted FIRE R/C, noise/control mixer, CV 555, diode R/C.
    double fire_control_lp_ = 0.0;
    Astable555 fire_555_{};
    double fire_rc_cap_ = 0.0;

    // Final resistor mixer input coupling capacitor and amplifier coupling cap.
    double fire_mix_cap_ = 0.0;
    double final_amp_cap_ = 0.0;
};

} // namespace board_galaxian

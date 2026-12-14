// Created by Jacob Hodgkins.
//
// Galaxian discrete-audio implementation.  The topology/component values mirror
// the original board model documented by MAME's galaxian_a.cpp: DAC-controlled
// background 555s, cascaded pitch counters, sampled 17-bit noise, HIT band-pass,
// FIRE CV-555/R-C path, and the resistor/capacitor output mixers.
#include "GalaxianAudio.h"
#include <algorithm>
#include <cmath>

namespace board_galaxian {
namespace {
constexpr double kSampleDt = 1.0 / static_cast<double>(GalaxianAudio::SampleRate);
constexpr double kTtl = 4.0;
constexpr double kVcc = 5.0;
constexpr double kSoundClock = 1536000.0;
constexpr double kNoiseClock = 122880.0; // (18.432 MHz / 3 * 2) / 100
constexpr double kNoiseLatch = 7920.0;    // 60 * 264 / 2

// Galaxian PCB resistor values (ohms).
constexpr double R15 = 100000.0;
constexpr double R16 = 220000.0;
constexpr double R17 = 470000.0;
constexpr double R18 = 1000000.0;
constexpr double R19 = 330000.0;
constexpr double R20 = 15000.0;
constexpr double R21 = 100000.0;
constexpr double R22 = 100000.0;
constexpr double R23 = 470000.0;
constexpr double R24 = 10000.0;
constexpr double R25 = 100000.0;
constexpr double R26 = 330000.0;
constexpr double R27 = 10000.0;
constexpr double R28 = 100000.0;
constexpr double R29 = 220000.0;
constexpr double R30 = 10000.0;
constexpr double R31 = 47000.0;
constexpr double R32 = 47000.0;
constexpr double R33 = 10000.0;
constexpr double R34 = 5100.0;
constexpr double R35 = 150000.0;
constexpr double R36 = 22000.0;
constexpr double R37 = 470000.0;
constexpr double R38 = 33000.0;
constexpr double R39 = 22000.0;
// MAME applies this measured/recording-derived HIT level correction as well.
constexpr double R40 = 2200.0 * 0.6;
constexpr double R41 = 100000.0;
constexpr double R43 = 2200.0;
constexpr double R44 = 10000.0;
constexpr double R45 = 22000.0;
constexpr double R46 = 10000.0;
constexpr double R47 = 2200.0;
constexpr double R48 = 2200.0;
constexpr double R49 = 10000.0;
constexpr double R50 = 22000.0;
constexpr double R51 = 33000.0;
constexpr double R52 = 15000.0;
constexpr double R91 = 10000.0;

// Capacitors (farads).
constexpr double C15 = 1.0e-6;
constexpr double C17 = 0.01e-6;
constexpr double C18 = 0.01e-6;
constexpr double C19 = 0.01e-6;
constexpr double C20 = 0.1e-6;
constexpr double C21 = 2.2e-6;
constexpr double C22 = 0.01e-6;
constexpr double C23 = 0.01e-6;
constexpr double C25 = 1.0e-6;
constexpr double C26 = 0.01e-6;
constexpr double C27 = 0.01e-6;
constexpr double C28 = 47.0e-6;
constexpr double C46 = 0.1e-6;

constexpr double kPi = 3.141592653589793238462643383279502884;
}

GalaxianAudio::GalaxianAudio() : ring_(RingSize, 0) {
    buildDacTable();
    buildHitFilter();
    reset();
}

double GalaxianAudio::parallel2(double a, double b) {
    return (a * b) / (a + b);
}

double GalaxianAudio::parallel3(double a, double b, double c) {
    return 1.0 / (1.0 / a + 1.0 / b + 1.0 / c);
}

double GalaxianAudio::rcCharge(double rc) {
    if (rc <= 0.0) return 1.0;
    return 1.0 - std::exp(-kSampleDt / rc);
}

double GalaxianAudio::rcChargeDt(double rc, double dt) {
    if (rc <= 0.0) return 1.0;
    return 1.0 - std::exp(-dt / rc);
}

void GalaxianAudio::buildDacTable() {
    // MAME DISCRETE_DAC_R1 Millman solution for:
    // R18,R17,R16,R15 = DAC bits 0..3, 4.0 V TTL-on, 4.4 V / R20 bias,
    // R19 to ground.  Precompute all 16 codes so the hot path is a lookup.
    const double resistors[4] = {R18, R17, R16, R15};
    double conductance = 1.0 / R20 + 1.0 / R19;
    for (double r : resistors) conductance += 1.0 / r;
    const double rTotal = 1.0 / conductance;
    const double iBias = 4.4 / R20;
    for (int code = 0; code < 16; ++code) {
        double current = iBias;
        for (int bit = 0; bit < 4; ++bit)
            if (code & (1 << bit)) current += kTtl / resistors[bit];
        bg_dac_[static_cast<std::size_t>(code)] = current * rTotal;
    }
}

void GalaxianAudio::buildHitFilter() {
    // MAME's DISC_OP_AMP_FILTER_IS_BAND_PASS_1M construction.
    const double rTotal = parallel2(R35, R36);
    const double fc = 1.0 / (2.0 * kPi * std::sqrt(rTotal * R37 * C22 * C23));
    const double damping = (C22 + C23) / std::sqrt((R37 / rTotal) * C22 * C23);
    const double gain = -(R37 / rTotal) * C23 / (C22 + C23);

    const double twoOverT = 2.0 * static_cast<double>(SampleRate);
    const double wc = static_cast<double>(SampleRate) * 2.0 *
                      std::tan(kPi * fc / static_cast<double>(SampleRate));
    const double wc2 = wc * wc;
    const double two2 = twoOverT * twoOverT;
    const double den = two2 + damping * wc * twoOverT + wc2;

    hit_filter_.a1 = 2.0 * (-two2 + wc2) / den;
    hit_filter_.a2 = (two2 - damping * wc * twoOverT + wc2) / den;
    hit_filter_.b0 = (damping * wc * twoOverT / den) * gain;
    hit_filter_.b1 = 0.0;
    hit_filter_.b2 = -hit_filter_.b0;
}

void GalaxianAudio::reset() {
    lfo_bits_.fill(0);
    sound_bits_.fill(0);
    pitch_ = 0;
    cycle_accum_ = 0;
    sample_counter_ = 0;
    std::fill(ring_.begin(), ring_.end(), 0);

    bg_cc_cap_ = 0.0;
    bg_cc_high_ = true;
    for (auto& o : bg_555_) { o.cap = 0.0; o.high = true; }
    bg_mix_cap_ = 0.0;

    // DSS_NOTE resets counter1 to the currently latched pitch and counter2 to 0.
    note_count1_ = pitch_;
    note_count2_ = 0;

    // MAME's 17-bit LFSR reset value is zero, then F0 is initialized from bits
    // 4/16 using XOR-with-inverted-input1 and stored in the extra feedback bit.
    noise_lfsr_ = 0;
    noise_f0_ = 1;
    noise_lfsr_ |= (1u << 17);
    noise_clock_phase_ = 0.0;
    noise_latch_phase_ = 0.0;
    sampled_noise_ = 0.0;

    hit_rc_cap_ = 0.0;
    hit_filter_.x1 = hit_filter_.x2 = 0.0;
    hit_filter_.y1 = hit_filter_.y2 = 0.0;

    fire_control_lp_ = 0.0;
    fire_555_.cap = 0.0;
    fire_555_.high = true;
    fire_rc_cap_ = 0.0;

    fire_mix_cap_ = 0.0;
    final_amp_cap_ = 0.0;
}

void GalaxianAudio::writeLfoBit(int bit, u8 value) {
    if (bit >= 0 && bit < 4)
        lfo_bits_[static_cast<std::size_t>(bit)] = static_cast<u8>(value & 1);
}

void GalaxianAudio::writeSoundBit(int bit, u8 value) {
    if (bit >= 0 && bit < 8)
        sound_bits_[static_cast<std::size_t>(bit)] = static_cast<u8>(value & 1);
}

void GalaxianAudio::writePitch(u8 value) {
    // Hardware latch changes the value reloaded by counter1 on its next overflow;
    // it does not restart the already-running counter phase.
    pitch_ = value;
}

s16 GalaxianAudio::clip(int v) {
    if (v > 32767) return 32767;
    if (v < -32768) return -32768;
    return static_cast<s16>(v);
}

void GalaxianAudio::clockNoiseLfsr() {
    // Exact logical stages used by galaxian_lfsr:
    // F1 = previous feedback bit; shift it into bit 0; then
    // F0 = bit4 XOR !bit16, stored in the extra feedback bit 17.
    const u32 previousFeedback = (noise_lfsr_ >> 17) & 1u;
    noise_lfsr_ = (noise_lfsr_ << 1) & 0x1ffffu;
    noise_lfsr_ = (noise_lfsr_ & ~1u) | previousFeedback;
    const u32 b4 = (noise_lfsr_ >> 4) & 1u;
    const u32 b16 = (noise_lfsr_ >> 16) & 1u;
    noise_f0_ = static_cast<int>((b4 ^ b16 ^ 1u) & 1u);
    noise_lfsr_ = (noise_lfsr_ & 0x1ffffu) |
                  (static_cast<u32>(noise_f0_) << 17);
}

double GalaxianAudio::stepSampledNoise() {
    // The source LFSR is intentionally run at RNG_RATE/100 because only a
    // 7.92 kHz D-flop sample is ultimately used by Galaxian's noise effects.
    noise_clock_phase_ += kNoiseClock / static_cast<double>(SampleRate);
    while (noise_clock_phase_ >= 1.0) {
        noise_clock_phase_ -= 1.0;
        clockNoiseLfsr();
    }

    // DISCRETE_SQUAREWFIX(... 7920 Hz ...) -> positive-edge D flip-flop.
    noise_latch_phase_ += kNoiseLatch / static_cast<double>(SampleRate);
    while (noise_latch_phase_ >= 1.0) {
        noise_latch_phase_ -= 1.0;
        sampled_noise_ = noise_f0_ ? 1.0 : 0.0;
    }
    return sampled_noise_;
}

double GalaxianAudio::stepBackgroundControl() {
    const int code = lfo_bits_[0] |
                     (lfo_bits_[1] << 1) |
                     (lfo_bits_[2] << 2) |
                     (lfo_bits_[3] << 3);
    const double vin = bg_dac_[static_cast<std::size_t>(code)];

    // Galaxian uses the type-0 constant-current 555: no Rbias/Rgnd/Rdis at
    // this stage. It charges C15 linearly from (5 - (Vin + 0.7)) / R21 and
    // discharges immediately from threshold to trigger.
    const double current = std::max(0.0, (kVcc - (vin + 0.7)) / R21);
    const double vLimit = vin + 0.7;
    double remaining = kSampleDt;
    int guard = 0;
    while (remaining > 0.0 && guard++ < 8) {
        if (bg_cc_high_) {
            if (current <= 0.0) {
                // The real discrete model applies a 10 MOhm bleed when the
                // current source is off. This condition is normally outside
                // Galaxian's adjusted operating range but is kept for parity.
                bg_cc_cap_ -= bg_cc_cap_ * rcChargeDt(10.0e6 * C15, remaining);
                remaining = 0.0;
            } else {
                const double slope = current / C15;
                const double target = std::min(vLimit, kVcc * 2.0 / 3.0);
                if (target <= bg_cc_cap_ || slope <= 0.0) {
                    bg_cc_cap_ = std::min(bg_cc_cap_, vLimit);
                    remaining = 0.0;
                } else {
                    const double tToThreshold = (target - bg_cc_cap_) / slope;
                    if (target >= kVcc * 2.0 / 3.0 && tToThreshold <= remaining) {
                        bg_cc_cap_ = kVcc * 2.0 / 3.0;
                        remaining -= std::max(0.0, tToThreshold);
                        bg_cc_high_ = false;
                    } else {
                        bg_cc_cap_ = std::min(vLimit, bg_cc_cap_ + slope * remaining);
                        remaining = 0.0;
                    }
                }
            }
        } else {
            // No discharge resistor: immediate transition to 1/3 Vcc.
            bg_cc_cap_ = kVcc / 3.0;
            bg_cc_high_ = true;
        }
    }

    const double opAmpGain = R33 / parallel3(R31, R32, R33);
    const double shifted = bg_cc_cap_ * opAmpGain - kVcc * R33 / R31;
    return std::max(0.0, std::min(kVcc, shifted));
}

double GalaxianAudio::stepAstable(Astable555& osc, bool enabled,
                                  double r1, double r2, double c,
                                  double controlVoltage, double highVoltage,
                                  bool energyOutput) {
    if (!enabled) {
        osc.cap = 0.0;
        osc.high = true;
        return 0.0;
    }

    if (controlVoltage < 0.25)
        return osc.high ? highVoltage : 0.0;

    const double threshold = controlVoltage;
    const double trigger = controlVoltage * 0.5;
    if (osc.cap >= threshold) osc.high = false;
    else if (osc.cap <= trigger) osc.high = true;

    double remaining = kSampleDt;
    double lastTransitionRemainder = -1.0;
    bool transitioned = false;
    int guard = 0;
    while (remaining > 0.0 && guard++ < 8) {
        if (osc.high) {
            const double rc = (r1 + r2) * c;
            const double old = osc.cap;
            const double next = old + (kVcc - old) * rcChargeDt(rc, remaining);
            if (next >= threshold && threshold > old) {
                const double ratio = (threshold - old) / (kVcc - old);
                const double t = -rc * std::log(std::max(1.0e-18, 1.0 - ratio));
                osc.cap = threshold;
                remaining -= std::min(remaining, std::max(0.0, t));
                osc.high = false;
                lastTransitionRemainder = remaining / kSampleDt;
                transitioned = true;
            } else {
                osc.cap = next;
                remaining = 0.0;
            }
        } else {
            const double rc = r2 * c;
            const double old = osc.cap;
            const double next = old * std::exp(-remaining / rc);
            if (next <= trigger && old > trigger) {
                const double t = rc * std::log(old / trigger);
                osc.cap = trigger;
                remaining -= std::min(remaining, std::max(0.0, t));
                osc.high = true;
                lastTransitionRemainder = remaining / kSampleDt;
                transitioned = true;
            } else {
                osc.cap = next;
                remaining = 0.0;
            }
        }
    }

    if (!energyOutput) return osc.high ? highVoltage : 0.0;
    if (!transitioned) return osc.high ? highVoltage : 0.0;
    const double x = std::max(0.0, std::min(1.0, lastTransitionRemainder));
    return highVoltage * (osc.high ? x : (1.0 - x));
}

void GalaxianAudio::stepPitch(double& qa, double& qc, double& qd) {
    // Exactly 8 SOUND_CLOCK ticks per 192 kHz output sample.  Average the TTL
    // bit energy over those eight substeps; this is the same anti-aliasing idea
    // used by MAME's x_time-aware note/bit decode, while keeping integer clocks.
    int hiA = 0, hiC = 0, hiD = 0;
    for (int sub = 0; sub < 8; ++sub) {
        if (pitch_ != 255) {
            ++note_count1_;
            if (note_count1_ > 255) {
                note_count1_ = pitch_;
                note_count2_ = (note_count2_ + 1) & 15;
            }
        }
        if (note_count2_ & 0x1) ++hiA;
        if (note_count2_ & 0x4) ++hiC;
        if (note_count2_ & 0x8) ++hiD;
    }
    qa = kTtl * static_cast<double>(hiA) / 8.0;
    qc = kTtl * static_cast<double>(hiC) / 8.0;
    qd = kTtl * static_cast<double>(hiD) / 8.0;
}

double GalaxianAudio::stepRcDisc5(double input, bool enabled,
                                  double r, double c, double& cap) {
    // Diode drop and asymmetric behavior of MAME's DST_RCDISC5.
    double u = input - 0.7;
    if (u < 0.0) u = 0.0;
    double diff = u - cap;
    if (enabled) {
        if (diff < 0.0) diff *= rcCharge(r * c);
        cap += diff;
        return cap;
    }
    if (diff > 0.0) cap = u;
    return 0.0;
}

double GalaxianAudio::stepHit(double sampledNoise) {
    // MAME graph: RCDISC5(NODE_155, NODE_152, GAL_INP_HIT, ...).
    // NODE_152 (sampled noise) controls the switch; HIT is the 4 V source.
    // These arguments are intentionally *not* interchangeable.
    const double hitLogic = sound_bits_[3] ? kTtl : 0.0;
    const double node155 = stepRcDisc5(hitLogic, sampledNoise != 0.0,
                                       R35 + R36, C21, hit_rc_cap_);

    // Millman input around the 2 V reference, then the exact 1M band-pass
    // biquad coefficients prepared in buildHitFilter().
    const double vRef = kVcc * R39 / (R38 + R39);
    const double rTotal = parallel2(R35, R36);
    const double current = (node155 - vRef) / R35 + (0.0 - vRef) / R36;
    const double v = current * rTotal;

    double out = -hit_filter_.a1 * hit_filter_.y1 - hit_filter_.a2 * hit_filter_.y2 +
                 hit_filter_.b0 * v + hit_filter_.b1 * hit_filter_.x1 +
                 hit_filter_.b2 * hit_filter_.x2 + vRef;
    hit_filter_.x2 = hit_filter_.x1;
    hit_filter_.x1 = v;
    hit_filter_.y2 = hit_filter_.y1;
    out = std::max(0.0, std::min(kVcc, out));
    hit_filter_.y1 = out - vRef;
    return out;
}

double GalaxianAudio::stepFire(double sampledNoise) {
    const bool fire = sound_bits_[5] != 0;

    // NODE_172 -> R47/C28 low-pass.  Logic high is 4 V while FIRE is off.
    const double node172 = fire ? 0.0 : kTtl;
    fire_control_lp_ += (node172 - fire_control_lp_) * rcCharge(R47 * C28);

    // Noise/control Millman mix feeding the 555 control-voltage pin.
    const double rPar = parallel2(R46, R48);
    const double node178 = rPar * ((sampledNoise * kTtl) / R46 +
                                  fire_control_lp_ / R48);

    const double node181 = stepAstable(fire_555_, true, R44, R45, C27,
                                       node178, 1.0, false);

    // MAME graph: RCDISC5(NODE_182, NODE_181, NODE_171, ...). The 555
    // output controls the switch and NODE_171 is the 4 V FIRE source.
    // This is what gives the shot its characteristic chopped R/C envelope.
    const double fireLogic = fire ? kTtl : 0.0;
    return stepRcDisc5(fireLogic, node181 != 0.0, R41, C25, fire_rc_cap_);
}

double GalaxianAudio::stepBackground(double controlVoltage) {
    const double a = stepAstable(bg_555_[0], sound_bits_[0] != 0,
                                 R22, R23, C17, controlVoltage, 4.5, true);
    const double b = stepAstable(bg_555_[1], sound_bits_[1] != 0,
                                 R25, R26, C18, controlVoltage, 4.5, true);
    const double c = stepAstable(bg_555_[2], sound_bits_[2] != 0,
                                 R28, R29, C19, controlVoltage, 4.5, true);

    // Three equal 10k resistor inputs, followed by C20 low-pass.
    const double rTotal = parallel3(R24, R27, R30);
    const double mixed = (a / R24 + b / R27 + c / R30) * rTotal;
    bg_mix_cap_ += (mixed - bg_mix_cap_) * rcCharge(rTotal * C20);
    return bg_mix_cap_;
}

double GalaxianAudio::mixPre(double qa, double qc, double qd, double background) const {
    double g = 1.0 / R51 + 1.0 / R50 + 1.0 / R34;
    double i = qa / R51 + qc / R50 + background / R34;

    // VOL1/VOL2 physically connect extra resistor paths; zero means open circuit.
    if (sound_bits_[6]) { g += 1.0 / R49; i += qc / R49; }
    if (sound_bits_[7]) { g += 1.0 / R52; i += qd / R52; }
    return i / g;
}

double GalaxianAudio::mixFinal(double pre, double hit, double fire) {
    // FIRE input coupling capacitor C26.  For a resistor mixer the capacitor sees
    // R43 || R91, exactly as MAME's discrete mixer implementation specifies.
    const double fireRc = parallel2(R43, R91) * C26;
    fire_mix_cap_ += (fire - fire_mix_cap_) * rcCharge(fireRc);
    const double fireHp = fire - fire_mix_cap_;

    const double conductance = 1.0 / R34 + 1.0 / R40 + 1.0 / R43 + 1.0 / R91;
    const double rTotal = 1.0 / conductance;
    double v = (pre / R34 + hit / R40 + fireHp / R43) * rTotal;

    // C46 is the output coupling cap. MAME deliberately uses 100k as the
    // representative downstream amplifier/speaker input impedance.
    final_amp_cap_ += (v - final_amp_cap_) * rcCharge(100000.0 * C46);
    v -= final_amp_cap_;
    return v;
}

s16 GalaxianAudio::synthSample() {
    const double sampledNoise = stepSampledNoise();
    const double bgControl = stepBackgroundControl();
    const double background = stepBackground(bgControl);

    double qa, qc, qd;
    stepPitch(qa, qc, qd);

    const double hit = stepHit(sampledNoise);
    const double fire = stepFire(sampledNoise);
    const double pre = mixPre(qa, qc, qd, background);
    const double finalV = mixFinal(pre, hit, fire);

    // Galaxian discrete output is NODE_280 * 32767.  Saturation here corresponds
    // to the host PCM endpoint, not to a hidden gain/normalization stage.
    return clip(static_cast<int>(std::lround(finalV * 32767.0)));
}

void GalaxianAudio::tick(int cpuTStates) {
    // 3.072 MHz / 192 kHz = exactly 16 CPU T-states per source sample.
    cycle_accum_ += cpuTStates;
    while (cycle_accum_ >= 16) {
        cycle_accum_ -= 16;
        const s16 s = synthSample();
        ring_[static_cast<std::size_t>(sample_counter_ & (RingSize - 1))] = s;
        ++sample_counter_;
    }
}

void GalaxianAudio::copySamplesSince(u64 cursor, std::vector<s16>& out, u64& nextCursor) const {
    const u64 end = sample_counter_;
    const u64 oldest = end > RingSize ? end - RingSize : 0;
    if (cursor < oldest) cursor = oldest;
    if (cursor > end) cursor = end;
    out.resize(static_cast<std::size_t>(end - cursor));
    for (u64 i = cursor; i < end; ++i)
        out[static_cast<std::size_t>(i - cursor)] =
            ring_[static_cast<std::size_t>(i & (RingSize - 1))];
    nextCursor = end;
}

} // namespace board_galaxian

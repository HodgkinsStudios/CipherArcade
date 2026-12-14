#include "KingBallAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <cmath>

namespace board_kingballoon {
namespace {

const double kRate = double(KingBallTiming::AudioSampleRateHz);
const double kDt = 1.0 / kRate;
const double kPi = 3.1415926535897932384626433832795;
const double kTtl = 4.0;

inline double rcAlpha(double r, double c) {
    return 1.0 - std::exp(-kDt / (r * c));
}
inline double parallel2(double a, double b) {
    return (a * b) / (a + b);
}
inline double clampd(double x, double lo, double hi) {
    return x < lo ? lo : (x > hi ? hi : x);
}

// Current MAME Galaxian/Moon-Cresta component values (and the King & Balloon
// board schematic) use these exact branches.  Values are in ohms/farads.
const double R15 = 100000.0;
const double R16 = 220000.0;
const double R17 = 470000.0;
const double R18 = 1000000.0;
const double R19 = 330000.0;
const double R20 = 15000.0;
const double R21 = 100000.0;
const double R22 = 100000.0;
const double R23 = 470000.0;
const double R24 = 10000.0;
const double R25 = 100000.0;
const double R26 = 330000.0;
const double R27 = 10000.0;
const double R28 = 100000.0;
const double R29 = 220000.0;
const double R30 = 10000.0;
const double R35 = 150000.0;
const double R36 = 22000.0;
const double R37 = 470000.0;
const double R40 = 2200.0 * 0.6; // MAME recording-matched volume trim.
const double R41 = 100000.0;
const double R43 = 2200.0;
const double R44 = 10000.0;
const double R45 = 22000.0;
const double R46 = 10000.0;
const double R47 = 2200.0;
const double R48 = 2200.0;
const double R49 = 10000.0;
const double R50 = 22000.0;
const double R51 = 33000.0;
const double R52 = 15000.0;
const double MCRST_R34 = 15000.0;

const double C15 = 1.0e-6;
const double C17 = 0.01e-6;
const double C18 = 0.01e-6;
const double C19 = 0.01e-6;
const double C20 = 0.1e-6;
const double C21 = 2.2e-6;
const double C22 = 0.01e-6;
const double C23 = 0.01e-6;
const double C25 = 1.0e-6;
const double C26 = 0.01e-6;
const double C27 = 0.01e-6;
const double C28 = 47.0e-6;
const double C46 = 0.1e-6;

// Static exponents for the three background 555s and passive network.
const double kBgChargeAlpha[3] = {
    rcAlpha(R22 + R23, C17),
    rcAlpha(R25 + R26, C18),
    rcAlpha(R28 + R29, C19)
};
const double kBgDischargeAlpha[3] = {
    rcAlpha(R23, C17),
    rcAlpha(R26, C18),
    rcAlpha(R29, C19)
};
const double kBgMixerAlpha = rcAlpha(1.0 / (1.0/R24 + 1.0/R27 + 1.0/R30), C20);
const double kHitReleaseAlpha = rcAlpha(R35 + R36, C21);
const double kFireControlAlpha = rcAlpha(R47, C28);
const double kFireChargeAlpha = rcAlpha(R44 + R45, C27);
const double kFireDischargeAlpha = rcAlpha(R45, C27);
const double kFireReleaseAlpha = rcAlpha(R41, C25);
const double kFireInputHpAlpha = rcAlpha(R43, C26);
const double kFinalHpAlpha = rcAlpha(100000.0, C46); // same average load MAME uses for cAmp.

// Speech-board filter values read from the original King & Balloon Sound
// Synthesizer PCB schematic: R28/R29/R30 = 2.2k with C11=.033u,
// C12=.0068u, C13=.0033u; the following stage adds R32=3.3k/C17=.0033u.
const double kSpeechAlpha[4] = {
    rcAlpha(2200.0, 0.033e-6),
    rcAlpha(2200.0, 0.0068e-6),
    rcAlpha(2200.0, 0.0033e-6),
    rcAlpha(3300.0, 0.0033e-6)
};
const double kSpeechDcAlpha = rcAlpha(47000.0, 0.1e-6);

struct HitCoefficients {
    double a1, a2, b0, b1, b2;
};

HitCoefficients makeHitCoefficients() {
    // Reproduce MAME's DISC_OP_AMP_FILTER_IS_BAND_PASS_1M coefficient math.
    const double rTotal = parallel2(R35, R36);
    const double fc = 1.0 / (2.0 * kPi * std::sqrt(rTotal * R37 * C22 * C23));
    const double damping = (C22 + C23) / std::sqrt((R37 / rTotal) * C22 * C23);
    const double gain = -(R37 / rTotal) * C23 / (C22 + C23);
    const double wc = kRate * 2.0 * std::tan(kPi * fc / kRate);
    const double twoT = 2.0 * kRate;
    const double wc2 = wc * wc;
    const double twoT2 = twoT * twoT;
    const double den = twoT2 + damping * wc * twoT + wc2;
    HitCoefficients c;
    c.a1 = 2.0 * (-twoT2 + wc2) / den;
    c.a2 = (twoT2 - damping * wc * twoT + wc2) / den;
    c.b0 = gain * damping * wc * twoT / den;
    c.b1 = 0.0;
    c.b2 = -c.b0;
    return c;
}
const HitCoefficients kHit = makeHitCoefficients();

} // anonymous namespace

KingBallAudio::KingBallAudio()
    : ring_(RingSamples), cache_valid_(true) {
    reset();
}

void KingBallAudio::reset() {
    ring_start_ = ring_count_ = 0;
    base_index_ = samples_generated_ = 0;
    cycle_remainder_ = 0;
    lfo_bits_ = sound_bits_ = pitch_ = 0;
    speech_dac_ = 8;

    noise_lfsr_ = 0;
    noise_rate_accum_ = noise_latch_accum_ = 0;
    noise_latched_ = false;

    lfo_cap_ = 5.0 / 3.0;
    for (unsigned i=0;i<3;++i) {
        bg_555_[i].cap = 0.0;
        bg_555_[i].charging = true;
    }
    bg_mix_lp_ = 0.0;

    pitch_tick_fraction_ = 0.0;
    pitch_counter_ = 0;

    hit_rc_cap_ = 0.0;
    hit_filter_.x1 = hit_filter_.x2 = hit_filter_.y1 = hit_filter_.y2 = 0.0;

    fire_control_cap_ = kTtl;
    fire_555_.cap = 0.0;
    fire_555_.charging = true;
    fire_rc_cap_ = 0.0;
    fire_input_hp_cap_ = 0.0;

    for (unsigned i=0;i<4;++i) speech_lp_[i] = 2.0;
    speech_dc_cap_ = 0.0;
    final_dc_cap_ = 0.0;

    cache_.clear();
    cache_valid_ = true;
}

void KingBallAudio::writeLfo(unsigned bit, u8 v) {
    if (bit < 4) {
        const u8 m = u8(1u << bit);
        if (v & 1) lfo_bits_ |= m; else lfo_bits_ &= u8(~m);
    }
}
void KingBallAudio::writeSound(unsigned bit, u8 v) {
    if (bit < 8) {
        const u8 m = u8(1u << bit);
        if (v & 1) sound_bits_ |= m; else sound_bits_ &= u8(~m);
    }
}
void KingBallAudio::writePitch(u8 v) { pitch_ = v; }
void KingBallAudio::writeSpeechDAC(u8 n) { speech_dac_ = n & 0x0f; }

bool KingBallAudio::noiseF0() const {
    const u32 b4 = (noise_lfsr_ >> 4) & 1u;
    const u32 b16 = (noise_lfsr_ >> 16) & 1u;
    return ((b4 ^ b16) ^ 1u) != 0;
}
void KingBallAudio::stepNoise() {
    const u32 fb = noiseF0() ? 1u : 0u;
    noise_lfsr_ = ((noise_lfsr_ << 1) & 0x1ffffu) | fb;
}

double KingBallAudio::lfoDacVoltage() const {
    // Exact Millman solutions for MAME's four-bit R1 ladder.  Precomputing the
    // 16 static voltages removes resistor math from the 192 kHz hot path.
    static const double table[16] = {
        3.357365822701, 3.403148083919, 3.454774889123, 3.500557150342,
        3.565467010058, 3.611249271277, 3.662876076481, 3.708658337700,
        3.815188434887, 3.860970696106, 3.912597501310, 3.958379762529,
        4.023289622245, 4.069071883463, 4.120698688667, 4.166480949886
    };
    return table[lfo_bits_ & 0x0f];
}

double KingBallAudio::stepBackground() {
    // Constant-current 555 used as the slow control oscillator (MAME type 0):
    // i=(5-(Vin+0.7))/100k, C=1u, 1/3..2/3 supply thresholds, instantaneous
    // discharge back to the trigger threshold.
    const double vin = lfoDacVoltage();
    double current = (5.0 - (vin + 0.7)) / R21;
    if (current < 0.0) current = 0.0;
    if (current > 0.0) {
        lfo_cap_ += (current / C15) * kDt;
        const double upper = 10.0 / 3.0;
        const double lower = 5.0 / 3.0;
        if (lfo_cap_ >= upper) {
            const double over = lfo_cap_ - upper;
            lfo_cap_ = lower + over;
            if (lfo_cap_ >= upper) lfo_cap_ = lower;
        }
    } else {
        lfo_cap_ -= lfo_cap_ * rcAlpha(10000000.0, C15);
    }

    // The following op-amp stage in the schematic/MAME netlist is a fixed
    // multiply/add followed by a 0..5 V clamp.
    const double rp = 1.0 / (1.0/47000.0 + 1.0/47000.0 + 1.0/10000.0);
    const double cv = clampd(lfo_cap_ * (10000.0 / rp) - 5.0 * 10000.0 / 47000.0, 0.0, 5.0);

    double voices[3] = {0.0,0.0,0.0};
    for (unsigned i=0;i<3;++i) {
        Astable555& s = bg_555_[i];
        if ((sound_bits_ & (1u << i)) == 0 || cv < 0.25) {
            s.cap = 0.0;
            s.charging = true;
            voices[i] = 0.0;
            continue;
        }
        const double threshold = cv;
        const double trigger = cv * 0.5;
        if (s.cap >= threshold) s.charging = false;
        else if (s.cap <= trigger) s.charging = true;

        if (s.charging) {
            s.cap += (5.0 - s.cap) * kBgChargeAlpha[i];
            if (s.cap >= threshold) { s.cap = threshold; s.charging = false; }
        } else {
            s.cap -= s.cap * kBgDischargeAlpha[i];
            if (s.cap <= trigger) { s.cap = trigger; s.charging = true; }
        }
        // Default 555 high output is Vcc-1.2 = 3.8 V.
        voices[i] = s.charging ? 3.8 : 0.0;
    }

    // Equal 10k passive inputs, then C20=.1u low-pass exactly as the netlist.
    const double passive = (voices[0] + voices[1] + voices[2]) / 3.0;
    bg_mix_lp_ += (passive - bg_mix_lp_) * kBgMixerAlpha;
    return bg_mix_lp_;
}

double KingBallAudio::stepPitch() {
    // 1.536 MHz / (256-pitch) clocks the common 74393.  Advancing the actual
    // four-bit counter keeps QA/QC/QD phase-locked and avoids the old three
    // unrelated square-wave approximation.
    const unsigned div = 256u - unsigned(pitch_);
    const double tickRate = 1536000.0 / double(div ? div : 1u);
    pitch_tick_fraction_ += tickRate / kRate;
    const unsigned ticks = unsigned(pitch_tick_fraction_);
    if (ticks) {
        pitch_tick_fraction_ -= double(ticks);
        pitch_counter_ = u8((unsigned(pitch_counter_) + ticks) & 0x0f);
    }
    return 0.0; // Counter voltages are mixed directly in generateSample().
}

double KingBallAudio::stepBiquad(BiquadState& s, double input) const {
    double y = -kHit.a1*s.y1 - kHit.a2*s.y2 + kHit.b0*input + kHit.b1*s.x1 + kHit.b2*s.x2;
    s.x2 = s.x1; s.x1 = input;
    s.y2 = s.y1; s.y1 = y;
    return y;
}

double KingBallAudio::stepHit() {
    // MAME's RCDISC5 model: with HIT asserted, sampled noise is 0/3.3 V;
    // after HIT releases the 172k*2.2u network provides the long decay.
    const double u = (sound_bits_ & 0x08) ? 3.3 : 0.0; // TTL 4 V minus diode.
    const double diff = u - hit_rc_cap_;
    double node155 = 0.0;
    if (noise_latched_) {
        if (diff < 0.0) hit_rc_cap_ += diff * kHitReleaseAlpha;
        else hit_rc_cap_ = u;
        node155 = hit_rc_cap_;
    } else {
        if (diff > 0.0) hit_rc_cap_ = u;
        node155 = 0.0;
    }

    // Exact topology/coefficient calculation of the R35/R36/R37,
    // C22/C23 op-amp band-pass.  Center around its 2 V reference; rail-limit
    // the reconstructed voltage like the original single-supply stage.
    const double rTotal = parallel2(R35, R36);
    const double vRef = 2.0;
    const double v = (((node155 - vRef) / R35) + ((0.0 - vRef) / R36)) * rTotal;
    const double centered = stepBiquad(hit_filter_, v);
    const double out = clampd(centered + vRef, 0.0, 3.5);
    return out;
}

double KingBallAudio::stepFire() {
    const bool fire = (sound_bits_ & 0x20) != 0;

    // NODE_173: inverted FIRE at 4 V, R47=2.2k, C28=47u.
    const double controlTarget = fire ? 0.0 : kTtl;
    fire_control_cap_ += (controlTarget - fire_control_cap_) * kFireControlAlpha;

    // NODE_178: conductance mix of sampled noise (through 10k) and the slow
    // control voltage (through 2.2k).  This is the 555 control voltage.
    const double noiseV = noise_latched_ ? kTtl : 0.0;
    const double req = parallel2(R46, R48);
    const double cv = req * (noiseV / R46 + fire_control_cap_ / R48);

    Astable555& s = fire_555_;
    double logic = 0.0;
    if (cv >= 0.25) {
        const double threshold = cv;
        const double trigger = cv * 0.5;
        if (s.cap >= threshold) s.charging = false;
        else if (s.cap <= trigger) s.charging = true;
        if (s.charging) {
            s.cap += (5.0 - s.cap) * kFireChargeAlpha;
            if (s.cap >= threshold) { s.cap = threshold; s.charging = false; }
        } else {
            s.cap -= s.cap * kFireDischargeAlpha;
            if (s.cap <= trigger) { s.cap = trigger; s.charging = true; }
        }
        logic = s.charging ? 1.0 : 0.0; // fire descriptor explicitly requests 1 V logic high.
    }

    // NODE_182: diode/RCDISC5.  When FIRE is active the oscillator gates a
    // 3.3 V waveform; after release, the 100k/1u capacitor supplies the tail.
    const double u = fire ? 3.3 : 0.0;
    const double diff = u - fire_rc_cap_;
    double node182 = 0.0;
    if (logic > 0.5) {
        if (diff < 0.0) fire_rc_cap_ += diff * kFireReleaseAlpha;
        else fire_rc_cap_ = u;
        node182 = fire_rc_cap_;
    } else {
        if (diff > 0.0) fire_rc_cap_ = u;
        node182 = 0.0;
    }

    // C26=.01u is in series with the FIRE input at the final Moon-Cresta mixer.
    fire_input_hp_cap_ += (node182 - fire_input_hp_cap_) * kFireInputHpAlpha;
    return node182 - fire_input_hp_cap_;
}

double KingBallAudio::stepSpeech() {
    // The Z80 writes only the upper nibble.  An ideal 4-bit R-2R output is the
    // correct transfer function; the original PCB then buffers and filters it.
    double v = 4.0 * double(speech_dac_) / 15.0;
    for (unsigned i=0;i<4;++i) {
        speech_lp_[i] += (v - speech_lp_[i]) * kSpeechAlpha[i];
        v = speech_lp_[i];
    }
    // Remove DAC DC before the speaker path; the 47k output stage/coupling
    // impedance makes this a very low audio-frequency high-pass.
    speech_dc_cap_ += (v - speech_dc_cap_) * kSpeechDcAlpha;
    return v - speech_dc_cap_;
}

s16 KingBallAudio::generateSample() {
    // MAME runs the 12.288 MHz RNG at /100 because only a sample is latched at
    // V2.  The separate V2 latch is 60*264/2 = 7.92 kHz in the discrete model.
    noise_rate_accum_ += 122880u;
    while (noise_rate_accum_ >= KingBallTiming::AudioSampleRateHz) {
        noise_rate_accum_ -= KingBallTiming::AudioSampleRateHz;
        stepNoise();
    }
    noise_latch_accum_ += 7920u;
    while (noise_latch_accum_ >= KingBallTiming::AudioSampleRateHz) {
        noise_latch_accum_ -= KingBallTiming::AudioSampleRateHz;
        noise_latched_ = noiseF0();
    }

    const double bg = stepBackground();
    stepPitch();
    const double hit = stepHit();
    const double fire = stepFire();
    const double speech = stepSpeech();

    const double qa = (pitch_counter_ & 0x01) ? kTtl : 0.0;
    const double qc = (pitch_counter_ & 0x04) ? kTtl : 0.0;
    const double qd = (pitch_counter_ & 0x08) ? kTtl : 0.0;

    // Moon-Cresta final passive mixer, which King & Balloon inherits.  The two
    // VOL inputs physically connect/disconnect the 10k QC and 15k QD branches.
    double g = 1.0/R51 + 1.0/R50 + 1.0/MCRST_R34 + 1.0/R40 + 1.0/R43;
    double i = qa/R51 + qc/R50 + bg/MCRST_R34 + hit/R40 + fire/R43;
    if (sound_bits_ & 0x40) { g += 1.0/R49; i += qc/R49; }
    if (sound_bits_ & 0x80) { g += 1.0/R52; i += qd/R52; }
    const double mainBoard = i / g;

    // C46=.1u is the final amplifier coupling capacitor.  MAME models the load
    // as 100k; use the same convention here.
    final_dc_cap_ += (mainBoard - final_dc_cap_) * kFinalHpAlpha;
    const double mainAc = mainBoard - final_dc_cap_;

    // MAME routes the King & Balloon 4-bit speech DAC to the speaker at 0.53.
    // Keep that relative route while leaving sensible headroom for simultaneous
    // FIRE/HIT/speech peaks.  Soft saturation approximates the original amp and
    // prevents host clipping without changing machine timing.
    double sample = mainAc * 0.78 + speech * 0.53;
    sample = std::tanh(sample * 0.82);
    long pcm = std::lround(sample * 32767.0);
    if (pcm > 32767) pcm = 32767;
    if (pcm < -32768) pcm = -32768;
    return s16(pcm);
}

void KingBallAudio::appendSample(s16 s) {
    if (ring_count_ == RingSamples) {
        const std::size_t drop = 4096;
        ring_start_ = (ring_start_ + drop) % RingSamples;
        ring_count_ -= drop;
        base_index_ += drop;
    }
    ring_[(ring_start_ + ring_count_) % RingSamples] = s;
    ++ring_count_;
    cache_valid_ = false;
}

void KingBallAudio::tickMainCycles(int cycles) {
    if (cycles <= 0) return;
    const u32 divisor = u32(KingBallTiming::MainCpuClockHz / KingBallTiming::AudioSampleRateHz); // exactly 16
    const u32 total = cycle_remainder_ + u32(cycles);
    u32 count = total / divisor;
    cycle_remainder_ = total % divisor;
    while (count--) { appendSample(generateSample()); ++samples_generated_; }
}

void KingBallAudio::copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const {
    out.clear();
    const u64 oldest = base_index_, newest = base_index_ + u64(ring_count_);
    u64 start = absoluteIndex < oldest ? oldest : absoluteIndex;
    if (start > newest) start = newest;
    const std::size_t off = std::size_t(start - oldest), want = ring_count_ - off;
    out.reserve(want);
    for (std::size_t i=0;i<want;++i) out.push_back(ring_[(ring_start_ + off + i) % RingSamples]);
    nextIndex = newest;
}
const std::vector<s16>& KingBallAudio::pendingSamples() const {
    if (!cache_valid_) { u64 n; copySamplesSince(base_index_, cache_, n); cache_valid_ = true; }
    return cache_;
}

} // namespace board_kingballoon

#include "FroggerAudio.h"
#include "../core/Timing.h"
#include <algorithm>
#include <cmath>

namespace board_frogger {

namespace {
// MAME's AY8910_RESISTOR_OUTPUT model for a 1k load. These are the
// equivalent AY output resistances derived from the measured AY NMOS model;
// Frogger feeds each one into the Konami analog filter netlist.
static const double kAyOutputResistance[16] = {
    557700046.0707421, 528196.2008735432, 376644.5257277859, 257309.6191261593,
    176856.3165212202, 119455.5285145738, 81126.2219983797, 49128.2112779375,
    40490.7042947082, 23760.2444859386, 16395.5426206693, 12674.8759079955,
    9342.8630504263, 7051.5689535585, 5454.2393935484, 4266.2322541857
};

inline double ayClockHz() {
    return static_cast<double>(FroggerTiming::SoundClockNumerator) /
           static_cast<double>(FroggerTiming::SoundCpuDivider);
}

inline double sourceSampleRate() {
    return static_cast<double>(FroggerTiming::AudioSampleHz);
}

inline double highpassAlpha() {
    // After the op-amp, R2=4.7k and VR=200R form a Thevenin source feeding
    // C=0.15uF and the 100k output load. Model that AC coupling directly.
    const double rThevenin = (4700.0 * 200.0) / (4700.0 + 200.0);
    const double rTotal = rThevenin + 100000.0;
    const double c = 0.15e-6;
    const double dt = 1.0 / sourceSampleRate();
    const double rc = rTotal * c;
    return rc / (rc + dt);
}
}

FroggerAudio::FroggerAudio() { reset(); }

void FroggerAudio::reset() {
    regs_.fill(0);
    selected_ = 0;
    selected_active_ = false;
    muted_ = false;
    filter_control_ = 0;
    // MAME/AY reset leaves each tone output low until its first period elapses.
    tone_phase_.fill(0.5);
    tone_step_.fill(0.0);
    noise_phase_ = 0.0;
    noise_step_ = 0.0;
    envelope_phase_ = 0.0;
    envelope_step_ = 0.0;

    // AY-3-8910 hardware/MAME reset state starts the 17-bit RNG at 1.
    noise_lfsr_ = 1u;
    noise_output_ = true;

    envelope_count_ = 0;
    envelope_attack_ = 0;
    envelope_hold_ = true;
    envelope_alternate_ = false;
    envelope_continue_ = false;
    envelope_holding_ = true;

    for (std::size_t ch = 0; ch < filter_cap_voltage_.size(); ++ch)
        filter_cap_voltage_[ch].fill(0.0);
    highpass_prev_input_ = 0.0;
    highpass_prev_output_ = 0.0;
    crystal_sample_accumulator_ = 0;
    ring_.fill(0);
    produced_samples_ = 0;

    for (int ch = 0; ch < 3; ++ch)
        updateToneStep(ch);
    updateNoiseStep();
    updateEnvelopeStep();
}

void FroggerAudio::addressWrite(u8 value) {
    // The AY address latch is active only when the upper programmed nibble is
    // zero. A mismatched upper nibble leaves the PSG bus high-impedance until
    // another valid address write.
    selected_active_ = (value & 0xf0u) == 0;
    if (selected_active_)
        selected_ = value & 0x0f;
}

void FroggerAudio::dataWrite(u8 value) {
    if (!selected_active_)
        return;

    // AY register widths are narrower than the data bus.
    static const u8 masks[16] = {
        0xff, 0x0f, 0xff, 0x0f, 0xff, 0x0f, 0x1f, 0xff,
        0x1f, 0x1f, 0x1f, 0xff, 0xff, 0x0f, 0xff, 0xff
    };
    regs_[selected_] = value & masks[selected_];

    if (selected_ <= 5)
        updateToneStep(selected_ >> 1);
    else if (selected_ == 6)
        updateNoiseStep();
    else if (selected_ == 11 || selected_ == 12)
        updateEnvelopeStep();
    else if (selected_ == 13)
        restartEnvelope(regs_[13]);
}

u8 FroggerAudio::dataRead(u8 soundLatch, u8 timerValue) const {
    if (!selected_active_)
        return 0xff;

    // AY-3-8910 I/O pins are open-collector style. MAME intentionally returns
    // the external callback on reads even when the direction bit says output;
    // Frogger relies on those callbacks for the sound latch and timer chain.
    if (selected_ == 14)
        return soundLatch;
    if (selected_ == 15)
        return timerValue;
    return regs_[selected_];
}

void FroggerAudio::updateToneStep(int channel) {
    if (channel < 0 || channel >= 3) return;
    int period = static_cast<int>(regs_[channel * 2]) |
                 ((static_cast<int>(regs_[channel * 2 + 1]) & 0x0f) << 8);
    if (period == 0) period = 1;
    tone_step_[static_cast<std::size_t>(channel)] =
        ayClockHz() / (16.0 * static_cast<double>(period) * sourceSampleRate());
}

void FroggerAudio::updateNoiseStep() {
    int period = regs_[6] & 0x1f;
    if (period == 0) period = 1;
    noise_step_ = ayClockHz() / (16.0 * static_cast<double>(period) * sourceSampleRate());
}

void FroggerAudio::updateEnvelopeStep() {
    int period = static_cast<int>(regs_[11]) | (static_cast<int>(regs_[12]) << 8);
    if (period == 0) period = 1;
    // AY-3-8910 uses a 16-level envelope and m_step=2 at the chip's
    // master/8 stream rate, so one envelope level advances at AYclk/(2*P).
    envelope_step_ = ayClockHz() /
                     (2.0 * static_cast<double>(period) * sourceSampleRate());
}

void FroggerAudio::restartEnvelope(u8 shape) {
    envelope_continue_ = (shape & 0x08) != 0;
    envelope_attack_ = (shape & 0x04) ? 15 : 0;
    envelope_alternate_ = (shape & 0x02) != 0;
    envelope_hold_ = (shape & 0x01) != 0;
    envelope_holding_ = false;
    envelope_count_ = 15;
    envelope_phase_ = 0.0;

    // AY documentation: C=0 is equivalent to a single envelope followed by
    // hold, with alternate forced to the attack state.
    if (!envelope_continue_) {
        envelope_hold_ = true;
        envelope_alternate_ = (envelope_attack_ != 0);
    }
}

void FroggerAudio::tickEnvelope() {
    if (envelope_holding_)
        return;

    --envelope_count_;
    if (envelope_count_ >= 0)
        return;

    if (envelope_hold_) {
        if (envelope_alternate_)
            envelope_attack_ ^= 15;
        envelope_holding_ = true;
        envelope_count_ = 0;
    } else {
        if (envelope_alternate_)
            envelope_attack_ ^= 15;
        envelope_count_ = 15;
    }
}

int FroggerAudio::envelopeLevel() const {
    return (envelope_count_ ^ envelope_attack_) & 15;
}

void FroggerAudio::tickSoundCpuTStates(int tstates) {
    if (tstates <= 0)
        return;

    // One sound-Z80 T-state is eight periods of the 14.318181 MHz crystal.
    // Produce exactly 192000 samples/s using integer phase accumulation.
    crystal_sample_accumulator_ += static_cast<u64>(tstates) * 8ull *
                                   static_cast<u64>(FroggerTiming::AudioSampleHz);
    while (crystal_sample_accumulator_ >= static_cast<u64>(FroggerTiming::SoundClockNumerator)) {
        crystal_sample_accumulator_ -= static_cast<u64>(FroggerTiming::SoundClockNumerator);
        generateSample();
    }
}

void FroggerAudio::generateSample() {
    bool toneHigh[3];
    for (int ch = 0; ch < 3; ++ch) {
        double& phase = tone_phase_[static_cast<std::size_t>(ch)];
        phase += tone_step_[static_cast<std::size_t>(ch)];
        if (phase >= 1.0) phase -= 1.0;
        toneHigh[ch] = phase < 0.5;
    }

    noise_phase_ += noise_step_;
    if (noise_phase_ >= 1.0) {
        noise_phase_ -= 1.0;
        // Verified AY-3-8910 polynomial: input is bit0 XOR bit3.
        const u32 feedback = (noise_lfsr_ ^ (noise_lfsr_ >> 3)) & 1u;
        noise_lfsr_ = (noise_lfsr_ >> 1) | (feedback << 16);
    }
    noise_output_ = (noise_lfsr_ & 1u) != 0;

    envelope_phase_ += envelope_step_;
    if (envelope_phase_ >= 1.0) {
        envelope_phase_ -= 1.0;
        tickEnvelope();
    }

    // Solve the Konami one-AY filter network at the source sample rate. Each
    // AY output is a dynamic resistor to +5V, followed by RI=1k into a node
    // loaded by RO=5k and two independently switched 270R/C branches.
    double summedOpAmpCurrent = 0.0;
    const u8 mixer = regs_[7];
    const double dt = 1.0 / sourceSampleRate();
    static const double caps[2] = { 0.22e-6, 0.047e-6 };
    const double switchR = 270.0;
    const double inputR = 1000.0;
    const double outputR = 5000.0;

    for (int ch = 0; ch < 3; ++ch) {
        const bool toneDisabled = ((mixer >> ch) & 1u) != 0;
        const bool noiseDisabled = ((mixer >> (ch + 3)) & 1u) != 0;
        const bool enabled = (toneDisabled || toneHigh[ch]) &&
                             (noiseDisabled || noise_output_);

        const u8 amp = regs_[8 + ch];
        const int programmedLevel = (amp & 0x10u) ? envelopeLevel() : (amp & 0x0f);
        const int level = enabled ? programmedLevel : 0;
        const double sourceR = kAyOutputResistance[level] + inputR;
        const unsigned int switches =
            static_cast<unsigned int>((filter_control_ >> (6 + ch * 2)) & 3u);

        double numerator = 5.0 / sourceR;
        double denominator = 1.0 / sourceR + 1.0 / outputR;
        double branchG[2] = { 0.0, 0.0 };
        for (int branch = 0; branch < 2; ++branch) {
            if ((switches & (1u << branch)) == 0)
                continue;
            const double c = caps[branch];
            const double gc = c / dt;
            const double g = gc / (1.0 + switchR * gc);
            branchG[branch] = g;
            numerator += g * filter_cap_voltage_[static_cast<std::size_t>(ch)][static_cast<std::size_t>(branch)];
            denominator += g;
        }

        const double nodeV = numerator / denominator;
        for (int branch = 0; branch < 2; ++branch) {
            if (branchG[branch] == 0.0)
                continue; // open 4066 switch: retain capacitor charge
            const double a = switchR * caps[branch] / dt;
            double& capV = filter_cap_voltage_[static_cast<std::size_t>(ch)][static_cast<std::size_t>(branch)];
            capV = (nodeV + a * capV) / (1.0 + a);
        }

        summedOpAmpCurrent += nodeV / outputR;
    }

    // The 741 stage is an inverting current summer with 2.2k feedback.
    const double opAmpVolts = -2200.0 * summedOpAmpCurrent;

    // R2=4.7k and VR=200R attenuate the op-amp output before the 0.15uF
    // coupling capacitor. The MAME netlist scales its OUT node by 1/0.05.
    const double preCapVolts = opAmpVolts * (200.0 / (4700.0 + 200.0));
    const double hp = highpassAlpha() *
        (highpass_prev_output_ + preCapVolts - highpass_prev_input_);
    highpass_prev_input_ = preCapVolts;
    highpass_prev_output_ = hp;
    const double loadGain = 100000.0 /
        (100000.0 + (4700.0 * 200.0) / (4700.0 + 200.0));
    const double normalized = hp * loadGain * 20.0;

    int sample = muted_ ? 0 : static_cast<int>(std::lround(normalized * 32767.0));
    sample = std::max(-32768, std::min(32767, sample));

    ring_[static_cast<size_t>(produced_samples_ % RingCapacity)] = static_cast<s16>(sample);
    ++produced_samples_;
}

void FroggerAudio::copySamplesSince(u64 cursor, std::vector<s16>& out, u64& newCursor) const {
    const u64 newest = produced_samples_;
    const u64 oldest = newest > RingCapacity ? newest - RingCapacity : 0;
    if (cursor < oldest)
        cursor = oldest;
    if (cursor > newest)
        cursor = newest;

    out.clear();
    out.reserve(static_cast<size_t>(newest - cursor));
    for (u64 i = cursor; i < newest; ++i)
        out.push_back(ring_[static_cast<size_t>(i % RingCapacity)]);
    newCursor = newest;
}

} // namespace board_frogger

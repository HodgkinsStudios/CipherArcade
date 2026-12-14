#pragma once

#include <array>
#include <cstddef>
#include <vector>
#include "../core/Types.h"

namespace board_frogger {

// Frogger's sound board has one AY-3-8910 driven from the 14.318181 MHz
// crystal / 8 sound-CPU clock. This class owns the PSG register/state model
// and a deterministic 192 kHz source ring consumed by the ALSA frontend.
class FroggerAudio {
public:
    FroggerAudio();

    void reset();
    void setMuted(bool muted) { muted_ = muted; }
    bool muted() const { return muted_; }

    void addressWrite(u8 value);
    void dataWrite(u8 value);
    u8 dataRead(u8 soundLatch, u8 timerValue) const;

    // Advance by sound-Z80 T-states. Samples are generated from a rational
    // 14.318181 MHz crystal relationship, avoiding frame-rate drift.
    void tickSoundCpuTStates(int tstates);

    // AV6..AV11 select two analog capacitor switches per AY channel.
    void setFilterControl(u16 offset) { filter_control_ = static_cast<u16>(offset & 0x0fffu); }
    u16 filterControl() const { return filter_control_; }

    void copySamplesSince(u64 cursor, std::vector<s16>& out, u64& newCursor) const;
    u64 producedSamples() const { return produced_samples_; }

private:
    void restartEnvelope(u8 shape);
    void tickEnvelope();
    void generateSample();
    int envelopeLevel() const;
    void updateToneStep(int channel);
    void updateNoiseStep();
    void updateEnvelopeStep();

    std::array<u8, 16> regs_;
    u8 selected_;
    bool selected_active_;
    bool muted_;
    u16 filter_control_;

    std::array<double, 3> tone_phase_;
    std::array<double, 3> tone_step_;
    double noise_phase_;
    double noise_step_;
    double envelope_phase_;
    double envelope_step_;
    u32 noise_lfsr_;
    bool noise_output_;

    int envelope_count_;
    int envelope_attack_;
    bool envelope_hold_;
    bool envelope_alternate_;
    bool envelope_continue_;
    bool envelope_holding_;

    // Capacitor voltages for the two independently switched filter branches
    // on each of the three AY channels (0.22uF and 0.047uF).
    std::array<std::array<double, 2>, 3> filter_cap_voltage_;
    double highpass_prev_input_;
    double highpass_prev_output_;

    u64 crystal_sample_accumulator_;

    static const size_t RingCapacity = 192000;
    std::array<s16, RingCapacity> ring_;
    u64 produced_samples_;
};

} // namespace board_frogger

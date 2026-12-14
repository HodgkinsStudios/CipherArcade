#pragma once
#include "../core/Types.h"
#include <vector>

namespace board_kingballoon {

// King & Balloon uses the Galaxian/Moon-Cresta discrete sound board plus a
// second Z80 driving a 4-bit DAC.  The emulation below keeps the digital
// counters/LFSR exact and models the documented RC/555/filter network at a
// fixed 192 kHz internal rate.  It intentionally lives outside the frontend so
// host audio cannot feed timing jitter back into the emulated machine.
class KingBallAudio {
public:
    KingBallAudio();
    void reset();
    void tickMainCycles(int cycles);
    void writeLfo(unsigned bit, u8 value);
    void writeSound(unsigned bit, u8 value);
    void writePitch(u8 value);
    void writeSpeechDAC(u8 nibble);
    bool noiseBit() const { return noise_latched_; }
    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    const std::vector<s16>& pendingSamples() const;
    u64 samplesGenerated() const { return samples_generated_; }

private:
    struct Astable555 {
        double cap;
        bool charging;
    };
    struct BiquadState {
        double x1, x2, y1, y2;
    };

    s16 generateSample();
    void appendSample(s16 s);
    void stepNoise();
    bool noiseF0() const;
    double lfoDacVoltage() const;
    double stepBackground();
    double stepPitch();
    double stepHit();
    double stepFire();
    double stepSpeech();
    double stepBiquad(BiquadState& state, double input) const;

    static const std::size_t RingSamples = 192000;
    std::vector<s16> ring_;
    mutable std::vector<s16> cache_;
    mutable bool cache_valid_;
    std::size_t ring_start_, ring_count_;
    u64 base_index_, samples_generated_;
    u32 cycle_remainder_;

    u8 lfo_bits_, sound_bits_, pitch_, speech_dac_;

    // 17-bit Galaxian LFSR and V2 sampling flip-flop.
    u32 noise_lfsr_;
    u32 noise_rate_accum_, noise_latch_accum_;
    bool noise_latched_;

    // Background: 4-bit resistor DAC -> constant-current 555 -> op-amp ->
    // three CV-controlled 555s -> passive mixer/RC low-pass.
    double lfo_cap_;
    Astable555 bg_555_[3];
    double bg_mix_lp_;

    // Pitch: programmable divider -> 74393 counter.
    double pitch_tick_fraction_;
    u8 pitch_counter_;

    // HIT path: RCDISC5 envelope followed by the documented op-amp band-pass.
    double hit_rc_cap_;
    BiquadState hit_filter_;

    // FIRE path: slow control RC, noise-weighted 555 CV, astable, RCDISC5,
    // then the coupling capacitor present at the Moon-Cresta final mixer.
    double fire_control_cap_;
    Astable555 fire_555_;
    double fire_rc_cap_;
    double fire_input_hp_cap_;

    // Speech synthesizer PCB analogue reconstruction.  The board schematic has
    // a buffered R-2R DAC followed by a multi-pole active/passive low-pass.
    double speech_lp_[4];
    double speech_dc_cap_;

    // Final Moon-Cresta passive mixer and amplifier coupling capacitor.
    double final_dc_cap_;
};

} // namespace board_kingballoon

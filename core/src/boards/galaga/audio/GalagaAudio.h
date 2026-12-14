#pragma once

#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_galaga {

struct AudioVoiceState {
    u32 frequency;
    u32 accumulator;
    u8 waveform;
    u8 volume;
};

struct GalagaAudioStateSnapshot {
    bool enabled;
    std::array<u8, 0x20> registers;
    std::array<AudioVoiceState, 3> voices;
    std::vector<s16> samples;
    u32 cycle_remainder;
    u64 samples_generated;
    u64 captured_sample_base_index;
    u64 register_writes;
    u64 nonzero_register_writes;
    bool exact54xx_mode;
    std::array<u8,3> exact54xx_outputs;
};

class GalagaAudio {
public:
    GalagaAudio();
    void reset();

    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool enabled() const { return enabled_; }

    void setWaveformPROM(const std::vector<u8>& prom);
    void write54xx(u8 value);
    void reset54xx();
    void set54xxExactMode(bool enabled) { exact54xx_mode_ = enabled; }
    bool exact54xxMode() const { return exact54xx_mode_; }
    void set54xxExactOutputs(u8 out0, u8 out1, u8 out2);
    const std::array<u8,3>& exact54xxOutputs() const { return exact54xx_outputs_; }
    void triggerExplosion();
    const std::vector<u8>& waveformPROM() const { return waveform_prom_; }

    void writeRegister(u8 index, u8 value);
    u8 registerValue(u8 index) const;

    const std::array<u8, 0x20>& registers() const { return registers_; }
    const std::array<AudioVoiceState, 3>& voices() const { return voices_; }

    void tick(int cpuCycles);
    const std::vector<s16>& pendingSamples() const;
    void clearSamples();
    u64 samplesGenerated() const { return samples_generated_; }
    u64 capturedSampleBaseIndex() const { return captured_sample_base_index_; }
    std::size_t capturedSampleCount() const { return sample_ring_count_; }
    void copySamplesSince(u64 absoluteIndex, std::vector<s16>& out, u64& nextIndex) const;
    u32 cycleRemainder() const { return cycle_remainder_; }
    u64 registerWrites() const { return register_writes_; }
    u64 nonZeroRegisterWrites() const { return nonzero_register_writes_; }

    GalagaAudioStateSnapshot captureState() const;
    void restoreState(const GalagaAudioStateSnapshot& state);

private:
    enum EnvelopeState { EnvOff = 0, EnvSustain = 1, EnvPause = 2, EnvRelease = 3 };
    struct Envelope54 {
        int state = EnvOff;
        u64 pos = 0;
        u32 add = 0;
        int currentVolume = 0;
        int releasePos = 0;
        std::array<u8, 4> params{{0,0,0,0}};
    };
    struct Filter2 {
        double a1 = 0.0, a2 = 0.0;
        double b0 = 0.0, b1 = 0.0, b2 = 0.0;
        double x0 = 0.0, x1 = 0.0, x2 = 0.0;
        double y0 = 0.0, y1 = 0.0, y2 = 0.0;
    };

    void rebuildVoiceForRegister(u8 index);
    s16 generateSample();
    void init54xxTables();
    void start54A();
    void start54B();
    void advance54xx();
    void advance54Envelope(Envelope54& env);
    void noise54Step();
    int calc54(const Envelope54& env, bool typeB) const;
    double filter54Step(Filter2& f, double input);
    static void setupBandpass(Filter2& f, double r1, double r2, double r3,
                              double c1, double c2, double relativeGain);
    double generate54xxSample();
    static double dac54CenteredVoltage(u8 value);

    bool enabled_;
    std::array<u8, 0x20> registers_;
    std::array<AudioVoiceState, 3> voices_;
    std::vector<u8> waveform_prom_;
    std::array<s8, 0x100> waveform_signed_;
    bool waveform_ready_;
    u8 active_voice_mask_;
    std::vector<s16> sample_ring_;
    std::size_t sample_ring_start_;
    std::size_t sample_ring_count_;
    mutable std::vector<s16> samples_linear_cache_;
    mutable bool samples_cache_valid_;
    void appendCapturedSample(s16 sample);
    void copyCapturedSamples(std::vector<s16>& out) const;
    u32 cycle_remainder_;
    u64 samples_generated_;
    u64 captured_sample_base_index_;
    u64 register_writes_;
    u64 nonzero_register_writes_;

    int n54_fetch_ = 0;
    int n54_fetch_mode_ = 0;
    Envelope54 n54_a_;
    Envelope54 n54_b_;
    std::array<u32, 257> n54_speeds_{};
    std::array<double,16> n54_dac_voltage_{};
    u32 n54_rng_ = 0x0fff;
    u64 n54_rng_pos_ = 0;
    u32 n54_rng_f0_ = 0;
    u32 n54_rng_f1_ = 0;
    u32 n54_rng_delay_ = 0;
    bool n54_b_will_change_ = false;
    u64 n54_b_delay_pos_ = 0;
    int n54_out_prev_ = 0;
    int n54_noise_a_ = 0;
    int n54_noise_b_ = 0;
    Filter2 n54_filter_a_; // output 0 / Galaga channel 3
    Filter2 n54_filter_b_; // output 1 / Galaga channel 2
    Filter2 n54_filter_c_; // output 2 / Galaga channel 1
    bool exact54xx_mode_ = false;
    std::array<u8,3> exact54xx_outputs_{{0,0,0}};
};

} // namespace board_galaga

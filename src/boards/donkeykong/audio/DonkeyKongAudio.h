#pragma once
#include "../core/Types.h"
#include "../cpu/MCS48.h"
#include "../cpu/MCS48Bus.h"
#include <array>
#include <vector>

namespace board_donkeykong {

class EmbeddedDonkeyKongRomSet;

// Donkey Kong two-board sound hardware. The digital path executes the original
// embedded MB8884 program/sample ROMs. The analog path below follows the
// Nintendo discrete component network at the emulator audio sample rate.
class DonkeyKongAudio : public MCS48Bus {
public:
    DonkeyKongAudio();
    void installRom(const EmbeddedDonkeyKongRomSet* rom);
    void reset();
    void powerOnReset();

    void setSoundCommand(u8 value);
    void setTrigger(int index, bool active);
    void setIrqLine(bool asserted);
    bool mainStatusBit() const;

    // Advance the independent sound/analog board in main-CPU clock units.
    // DK produces exactly one 192 kHz analog integration sample per 16
    // 3.072 MHz main-CPU clocks.
    void advanceCpuClocks(int cpuClocks);
    void generateFrame(); // compatibility helper; not used by the live board scheduler
    void copySamplesSince(u64 cursor, std::vector<s16>& out, u64& nextCursor) const;
    u64 sampleCount() const { return total_samples_; }

    u16 soundCpuPC() const { return sound_cpu_.pc(); }
    u64 soundCpuCycles() const { return sound_cpu_.totalCycles(); }
    u8 dacValue() const { return dac_value_; }
    u8 soundP2() const { return virtual_p2_; }
    const std::array<u64,256>& soundOpcodeCounts() const { return sound_cpu_.opcodeCounts(); }
    u64 soundExternalInterrupts() const { return sound_cpu_.externalInterrupts(); }
    u64 soundTimerInterrupts() const { return sound_cpu_.timerInterrupts(); }

    u8 programRead(u16 address) override;
    u8 externalRead(u8 address) override;
    void externalWrite(u8 address, u8 value) override;
    u8 busRead() override;
    void busWrite(u8 value) override;
    u8 portRead(int port, u8 latch) override;
    void portWrite(int port, u8 value) override;
    bool testRead(int test) override;

private:
    void resetInternal(bool powerOn);

    struct RcdModState {
        double vcap = 0.0;
        bool prepared = false;
        double clamp_coeff[2] = {0.0,0.0};
        double normal_coeff[4] = {0.0,0.0,0.0,0.0};
        double vd_gain[4] = {0.0,0.0,0.0,0.0};
        double out_gain[2] = {0.0,0.0};
    };
    struct Rcd2State {
        double vout = 0.0;
        bool prepared = false;
        double coeff[2] = {0.0,0.0};
    };
    struct RcIntegrateState {
        double vcap = 0.0;
        double vce = 0.0;
        bool prepared = false;
        double gain = 0.0;
        double f = 0.0;
        double exp0 = 0.0;
        double exp1 = 0.0;
        double cexp0 = 0.0;
        double cexp1 = 0.0;
        double iqc07 = 0.0;
    };
    struct InverterOscState {
        double vcap = 0.0;
        double vg2old = 0.0;
        bool prepared = false;
        double coeff_unclamped = 0.0;
        double coeff_clamped = 0.0;
    };
    struct Astable555State {
        double vcap = 0.0;
        bool charging = true;
        bool prepared = false;
        double tau_charge = 0.0;
        double tau_discharge = 0.0;
        double exp_charge_full = 0.0;
        double exp_discharge_full = 0.0;
    };
    struct CustomMixerState {
        double out = 0.0;
        bool prepared = false;
        double i_in1[2] = {0.0,0.0};
        double r_total[2] = {0.0,0.0};
        double coeff[2] = {0.0,0.0};
    };

    void advanceSoundCpuOneSample();
    void generateOneSample();
    double filterDac(double inputVolts);
    void stepNoiseClock();
    double synthStomp();
    double synthJump();
    double synthWalk();
    double finalMixer(double stomp, double jump, double dac, double walk);
    double outputAmplifier(double input);

    static double parallelR(double a, double b);
    static double voltageDivider(double rTop, double rBottom);
    static double rcCoeff(double resistance, double capacitance);
    static double stepRcdMod(RcdModState& s, double in1, double in2,
                             double r1, double r2, double r3, double r4,
                             double c, double vp);
    static double stepRcd2(Rcd2State& s, bool sw, double in0, double r0,
                           double in1, double r1, double c);
    static double stepRcIntegrate(RcIntegrateState& s, double input,
                                  double r1, double r2, double r3,
                                  double c, double vp, int type);
    static double stepInverterOsc(InverterOscState& s, bool type2,
                                  double rc, double rp, double c);
    static double stepCustomMixer(CustomMixerState& s, bool in1, double in2,
                                  double r1, double r2, double r3, double r4,
                                  double c, double vp);
    static double step555Cv(Astable555State& s, double control,
                            double r1, double r2, double c);
    static double stepCrFilter(double input, double r, double c, double& cap);
    static double clampUnit(double value);

    const EmbeddedDonkeyKongRomSet* rom_;
    MCS48 sound_cpu_;

    u8 command_latch_;
    std::array<bool,8> trigger_;
    u8 virtual_p2_;
    u8 dac_value_;
    u8 bus_output_;
    bool irq_line_;
    // Exact 400 kHz / 192 kHz = 25/12 machine-cycle scheduler. Keeping this
    // as an integer phase avoids long-run floating drift between the MB8884
    // and the analog sample clock. Units are twelfths of a machine cycle.
    s64 sound_cycle_phase_;
    int source_clock_phase_;

    // DAC discharge/Sallen-Key filter.
    double dac_x1_;
    double dac_x2_;
    double dac_y1_;
    double dac_y2_;
    double dac_decay_;

    // Noise source and LS161 counter used by stomp.
    u32 noise_lfsr_;
    unsigned noise_clock_divider_;
    bool noise_f0_;
    bool noise_prev_f0_;
    u8 noise_counter_;

    // Discrete sound component state.
    RcdModState stomp_mod_;
    Rcd2State stomp_rc2_;
    RcIntegrateState stomp_integrator_;

    InverterOscState jump_inv_;
    CustomMixerState jump_cv_mix_;
    Astable555State jump_555_;
    RcdModState jump_mod_;
    Rcd2State jump_rc2_;
    RcIntegrateState jump_integrator_;

    InverterOscState walk_inv_;
    CustomMixerState walk_cv_mix_;
    Astable555State walk_555_;
    RcdModState walk_mod_;
    double walk_cr_cap_;

    // Final 47K resistor mixer and post-amplifier network.
    double mixer_cf_cap_;
    double mixer_camp_cap_;
    RcIntegrateState amp_integrator_;
    double hp1_cap_;
    double hp2_cap_;

    // Fixed circular presentation buffer. Deterministic validation uses the
    // cumulative stream hash/peak below, so retaining audio never requires a
    // front erase/memmove and long headless runs remain O(n).
    u64 total_samples_;
    std::vector<s16> captured_ring_;
    std::size_t captured_ring_write_;
    std::size_t captured_ring_count_;
    u64 cumulative_audio_hash_;
    int cumulative_audio_peak_;

public:
    u64 cumulativeAudioHash() const { return cumulative_audio_hash_; }
    int cumulativeAudioPeak() const { return cumulative_audio_peak_; }
};

} // namespace board_donkeykong

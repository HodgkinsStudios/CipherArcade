#pragma once

#include "../core/Types.h"
#include <array>

namespace board_pacmania {

// Yamaha YM2151 (OPM) synthesis core used by Namco System 1.
// The board supplies a 3.579545 MHz clock; the chip emits one stereo sample
// every 64 input clocks. Timers/status remain owned by Emulator so the sound
// CPU sees them at scheduler granularity; this class owns the audio datapath.
class Ym2151Synth {
public:
    static const int ClockHz = 3579545;
    static const int ClockDivider = 64;

    Ym2151Synth();
    void reset();
    void write(u8 reg,u8 data);
    void csmTrigger();

    // Generates one native YM2151/YM3012 stereo sample.
    void generate(int& left,int& right);
    u64 samplesGenerated() const { return samples_generated_; }

private:
    enum EnvState { Attack=0, Decay=1, Sustain=2, Release=3 };
    struct Operator {
        u32 phase;
        u32 step;
        u16 env;
        u8 state;
        bool key;
        int out;
        Operator():phase(0),step(0),env(1023),state(Release),key(false),out(0){}
    };
    struct Channel {
        Operator op[4];
        int fb0,fb1;
        Channel():fb0(0),fb1(0){}
    };

    void buildTables();
    void updateChannel(int ch);
    void updateOperator(int ch,int op);
    void keyWrite(u8 data);
    void setKey(int ch,int op,bool on,bool csm=false);
    void clockEnvelope(Operator& op,int ch,int opIndex);
    int operatorSample(int ch,int opIndex,int modulation,bool useNoise);
    int envRate(int ch,int opIndex,EnvState state) const;
    int totalAttenuation(int ch,int opIndex) const;
    u32 phaseStep(int ch,int opIndex,int pm) const;
    int lfoPm() const;
    int lfoAm(int ch) const;
    void clockLfoNoise();
    int regOffsetToOperator(int reg) const;

    std::array<u8,256> regs_;
    std::array<Channel,8> ch_;
    std::array<int,1024> sine_;
    std::array<int,1024> amp_;
    u32 env_counter_;
    u32 lfo_counter_;
    u32 noise_lfsr_;
    u8 noise_counter_;
    bool noise_state_;
    u8 lfo_am_raw_;
    int lfo_pm_raw_;
    u8 amd_,pmd_;
    int csm_release_count_;
    u64 samples_generated_;
};

} // namespace board_pacmania

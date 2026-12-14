#pragma once
#include "../core/Types.h"
#include <vector>
namespace invemu {
class SpaceInvadersAudio {
public:
    SpaceInvadersAudio();
    void reset();
    void writePort3(u8 value);
    void writePort5(u8 value);
    void tick(int cpuCycles);
    void copySamplesSince(u64 absoluteIndex,std::vector<s16>& out,u64& nextIndex) const;
    u64 samplesGenerated() const { return samples_generated_; }
    bool masterSoundEnabled() const { return master_sound_enabled_; }
    u8 fleetData() const { return fleet_data_; }
private:
    struct OneShot { int remaining=0,total=0; double phase=0.0; double freq=0.0; };
    static const std::size_t RingSize=192000;
    void trigger(OneShot& s,double seconds,double freq);
    s16 generateSample();
    void append(s16 s);
    double nextNoise();
    double fleetSample(double sampleRate);

    u8 port3_,port5_;
    bool master_sound_enabled_;
    bool ufo_on_;
    bool bonus_on_;
    bool saucer_hit_on_;
    u8 fleet_data_;

    double ufo_phase_,ufo_lfo_phase_;
    double bonus_phase_fast_,bonus_phase_slow_;
    double saucer_hit_phase_,saucer_hit_env_;
    double fleet_phase_,fleet_filter1_,fleet_filter2_;
    double fleet_frequency_,fleet_duty_;

    // Midway's common noise source is a 17-bit LFSR clocked at a measured
    // 7.515 kHz.  The accumulator makes that clock exact relative to 192 kHz.
    u32 noise_lfsr_;
    u64 noise_clock_accum_;

    OneShot shot_,explosion_,invader_hit_;
    std::vector<s16> ring_;
    std::size_t ring_start_,ring_count_;
    u64 ring_base_,samples_generated_;
    u64 sample_clock_accum_;
};
}

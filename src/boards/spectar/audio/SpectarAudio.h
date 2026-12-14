#pragma once
#include "../core/Types.h"
#include <vector>

namespace board_spectar {

class SpectarAudio {
public:
    static const int SampleRate = 192000;
    SpectarAudio();
    void reset();
    void advanceCycles(int cycles);
    void control1(u8 data);
    void control2(u8 data);
    void copySamplesSince(u64 cursor, std::vector<s16>& out, u64& nextCursor) const;
    u64 sampleCount() const { return total_samples_; }

private:
    s16 renderSample();
    void triggerShot();
    void triggerCrash(bool longExplosion);
    int noiseSample();

    std::vector<s16> ring_;
    u64 total_samples_;
    u64 sample_accum_;
    std::size_t ring_write_;
    u8 port1_last_;
    u8 tone_freq_;
    bool tone_active_;
    bool tone_audible_;
    double tone_phase_;
    double tone_playback_rate_;
    int shot_left_;
    int crash_left_;
    bool crash_long_;
    bool spectar_loop_on_;
    bool spectar_loop_slow_;
    double spectar_phase_;
    u32 lfsr_;
};

} // namespace board_spectar

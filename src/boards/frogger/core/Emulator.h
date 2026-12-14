#pragma once

#include <string>
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/FroggerVideo.h"
#include "../audio/FroggerAudio.h"
#include "../input/FroggerInput.h"

namespace board_frogger {

class Emulator {
public:
    Emulator();

    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void runFrame();

    bool romLoaded() const { return rom_loaded_; }
    FroggerVideo& video() { return video_; }
    const FroggerVideo& video() const { return video_; }
    FroggerAudio& audio() { return audio_; }
    const FroggerAudio& audio() const { return audio_; }
    FroggerInput& input() { return input_; }
    const FroggerInput& input() const { return input_; }
    const Z80& mainCpu() const { return main_cpu_; }
    const Z80& soundCpu() const { return sound_cpu_; }
    u64 watchdogReads() const { return main_bus_.watchdogReads(); }
    u64 watchdogResets() const { return watchdog_resets_; }

private:
    class SoundTimingObserver : public Z80TimingObserver {
    public:
        explicit SoundTimingObserver(FroggerAudio& audio) : audio_(audio) {}
        void onCpuTStates(int tstates) override { audio_.tickSoundCpuTStates(tstates); }
    private:
        FroggerAudio& audio_;
    };

    void synchronizeSoundToMain();

    FroggerInput input_;
    FroggerVideo video_;
    FroggerAudio audio_;
    FroggerMainBus main_bus_;
    FroggerSoundBus sound_bus_;
    Z80 main_cpu_;
    Z80 sound_cpu_;
    SoundTimingObserver sound_timing_;

    u8 sound_latch_;
    u8 sound_control_;
    bool rom_loaded_;
    u64 next_frame_cycle_;
    u64 next_vblank_cycle_;
    u64 last_watchdog_reads_;
    unsigned int watchdog_vblanks_without_read_;
    u64 watchdog_resets_;
};

} // namespace board_frogger

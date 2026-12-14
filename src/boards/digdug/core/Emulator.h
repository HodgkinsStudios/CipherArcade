#pragma once
#include "Types.h"
#include "Timing.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/DigDugVideo.h"
#include "../audio/PacmanAudio.h"
#include "../input/PacmanInput.h"
#include "../rom/RomSet.h"
#include <array>
#include <string>

namespace board_digdug {

struct EmulatorRuntimeStateSnapshot {
    bool rom_loaded;
    std::array<Z80StateSnapshot,3> cpus;
    BusStateSnapshot bus;
    PacmanAudioCoreStateSnapshot audio;
    PacmanInputStateSnapshot input;
    u64 machine_cycle;
    u64 frame_counter;
    std::array<u64,3> cpu_time;
    u64 next_vblank;
    u64 next_frame;
    u64 next_sound_nmi;
    u64 next_06_edge;
    u8 last_06_control;
    bool io06_read_stretch;
    u64 last_watchdog_writes;
    u32 watchdog_age_frames;
    u64 watchdog_reset_count;
};

struct EmulatorStateSnapshot {
    bool rom_loaded;
    std::array<Z80StateSnapshot,3> cpus;
    BusStateSnapshot bus;
    DigDugVideoStateSnapshot video;
    PacmanAudioStateSnapshot audio;
    PacmanInputStateSnapshot input;
    u64 machine_cycle;
    u64 frame_counter;
    std::array<u64,3> cpu_time;
    u64 next_vblank;
    u64 next_frame;
    u64 next_sound_nmi;
    u64 next_06_edge;
    u8 last_06_control;
    bool io06_read_stretch;
    u64 last_watchdog_writes;
    u32 watchdog_age_frames;
    u64 watchdog_reset_count;
};

class Emulator {
public:
    Emulator();
    bool loadRomSet(const std::string& path,std::string& error);
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void powerCycle();
    void runFrame();
    void runFrames(u64 n);

    bool romLoaded() const{return rom_loaded_;}
    u64 frameCounter() const{return frame_counter_;}
    u64 machineCycle() const{return machine_cycle_;}
    u64 watchdogResetCount() const{return watchdog_reset_count_;}

    Z80& cpu(){return cpus_[0];}
    const Z80& cpu()const{return cpus_[0];}
    Z80& cpu(int i){return cpus_[i];}
    const Z80& cpu(int i)const{return cpus_[i];}
    Bus& bus(){return bus_;}
    const Bus& bus()const{return bus_;}
    DigDugVideo& video(){return video_;}
    const DigDugVideo& video()const{return video_;}
    PacmanAudio& audio(){return audio_;}
    const PacmanAudio& audio()const{return audio_;}
    PacmanInput& input(){return input_;}
    const PacmanInput& input()const{return input_;}
    RomSet& romSet(){return rom_set_;}
    const RomSet& romSet()const{return rom_set_;}

    EmulatorRuntimeStateSnapshot captureRuntimeStateSnapshot() const;
    bool restoreRuntimeStateSnapshot(const EmulatorRuntimeStateSnapshot& state);
    EmulatorStateSnapshot captureStateSnapshot() const;
    bool restoreStateSnapshot(const EmulatorStateSnapshot& state);

private:
    bool installRomSet(const RomSet& r,std::string& error);
    void resetMachine(bool cold,bool watchdog);
    void runTo(u64 targetCycle);
    void runCpusTo(u64 targetCycle);
    void serviceEvents();
    void sync06Timer();
    u64 io06PeriodCycles() const;

    Z80 cpus_[3];
    Bus bus_;
    DigDugVideo video_;
    PacmanAudio audio_;
    PacmanInput input_;
    RomSet rom_set_;
    bool rom_loaded_;
    u64 machine_cycle_;
    u64 frame_counter_;
    u64 cpu_time_[3];
    u64 next_vblank_;
    u64 next_frame_;
    u64 next_sound_nmi_;
    u64 next_06_edge_;
    u8 last_06_control_;
    bool io06_read_stretch_;
    u64 last_watchdog_writes_;
    u32 watchdog_age_frames_;
    u64 watchdog_reset_count_;
};

} // namespace board_digdug

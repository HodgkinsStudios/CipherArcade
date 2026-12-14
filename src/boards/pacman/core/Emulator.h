#pragma once

#include "Types.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/PacmanVideo.h"
#include "../audio/PacmanAudio.h"
#include "../input/PacmanInput.h"
#include "../rom/RomSet.h"
#include "../debug/InspectionHub.h"
#include "../debug/TestingAPI.h"
#include <string>
#include <vector>

namespace pacman_core {

struct EmulatorScheduledControlSnapshot {
    u64 cycle;
    TestControl control;
    bool pressed;
    u64 sequence;
};

struct EmulatorRuntimeStateSnapshot {
    bool rom_loaded;
    Z80StateSnapshot cpu;
    BusStateSnapshot bus;
    PacmanAudioCoreStateSnapshot audio;
    PacmanInputStateSnapshot input;

    u64 machine_cycle;
    u64 reset_epoch_cycle;
    u64 frame_counter;
    u64 next_scanline_cycle;
    u64 next_vblank_cycle;
    u64 next_frame_cycle;
    int current_scanline;
    bool vblank_active;

    u64 last_watchdog_writes;
    u32 watchdog_age_vblanks;
    bool pending_watchdog_reset;
    u64 watchdog_reset_count;
    u64 soft_reset_count;

    std::vector<EmulatorScheduledControlSnapshot> scheduled_controls;
    u64 scheduled_control_sequence;
};

struct EmulatorStateSnapshot {
    bool rom_loaded;
    Z80StateSnapshot cpu;
    BusStateSnapshot bus;
    PacmanVideoStateSnapshot video;
    PacmanAudioStateSnapshot audio;
    PacmanInputStateSnapshot input;

    u64 machine_cycle;
    u64 reset_epoch_cycle;
    u64 frame_counter;
    u64 next_scanline_cycle;
    u64 next_vblank_cycle;
    u64 next_frame_cycle;
    int current_scanline;
    bool vblank_active;

    u64 last_watchdog_writes;
    u32 watchdog_age_vblanks;
    bool pending_watchdog_reset;
    u64 watchdog_reset_count;
    u64 soft_reset_count;

    std::vector<EmulatorScheduledControlSnapshot> scheduled_controls;
    u64 scheduled_control_sequence;
};

class Emulator : public Z80TimingObserver {
public:
    Emulator();

    bool loadRomSet(const std::string& path, std::string& error);
    bool loadVerifiedMemory(const std::vector<RomMemoryFile>& files, std::string& error);
    // Clone the currently installed ROM/PROM set from another emulator instance.
    // This is used by trusted plugin-owned headless workers so they evaluate the
    // exact same ROM bytes without re-reading archives or depending on paths.
    bool cloneLoadedRomSetFrom(const Emulator& other, std::string& error);
    void reset();
    // Cold power-cycle for deterministic experiments: writable RAM/device state,
    // counters, scheduler and inputs return to the same post-ROM-load baseline.
    void powerCycle();

    // Fast-headless mode preserves CPU/RAM/device-visible behavior while
    // skipping presentation-only raster composition and PCM sample generation.
    // It is intentionally opt-in so normal emulation remains byte-for-byte on
    // the existing execution path.
    void setFastHeadless(bool enabled) { fast_headless_ = enabled; }
    bool fastHeadless() const { return fast_headless_; }

    // Every execution path advances CPU and board events together. The Z80 now
    // reports bus-cycle-sized T-state chunks, so VBLANK/raster/audio events can
    // occur inside a multi-cycle instruction rather than being delayed until its
    // return boundary.
    int stepInstruction();
    void runFrame();
    void runFrames(u64 count);

    // Z80TimingObserver
    void onCpuTStates(int tstates);

    bool romLoaded() const { return rom_loaded_; }
    u64 frameCounter() const { return frame_counter_; }
    u64 machineCycle() const { return machine_cycle_; }
    u64 resetEpochCycle() const { return reset_epoch_cycle_; }
    u64 cyclesSinceReset() const { return machine_cycle_ - reset_epoch_cycle_; }
    u64 nextScanlineCycle() const { return next_scanline_cycle_; }
    u64 nextVblankCycle() const { return next_vblank_cycle_; }
    u64 nextFrameCycle() const { return next_frame_cycle_; }
    int currentScanline() const { return current_scanline_; }
    int horizontalPixel() const {
        return static_cast<int>(((machine_cycle_ % PacmanTimingCyclesPerScanline()) * 2ULL) %
                                static_cast<u64>(PacmanTimingHorizontalTotal()));
    }
    bool vblankActive() const { return vblank_active_; }
    bool watchdogResetPending() const { return pending_watchdog_reset_; }
    u64 watchdogResetCount() const { return watchdog_reset_count_; }
    u64 softResetCount() const { return soft_reset_count_; }
    u32 watchdogAgeVblanks() const { return watchdog_age_vblanks_; }

    // Deterministic input/replay support. The timestamp is the monotonic board
    // T-state, not CPU-relative time (which resets when RESET is asserted).
    bool scheduleControlAtCycle(u64 machineCycle, TestControl control, bool pressed);
    bool scheduleControlAfterCycles(u64 deltaCycles, TestControl control, bool pressed);
    void clearScheduledControls();
    std::size_t scheduledControlCount() const { return scheduled_controls_.size(); }
    u64 nextScheduledControlCycle() const;

    Z80& cpu() { return cpu_; }
    const Z80& cpu() const { return cpu_; }
    Bus& bus() { return bus_; }
    const Bus& bus() const { return bus_; }
    PacmanVideo& video() { return video_; }
    const PacmanVideo& video() const { return video_; }
    PacmanAudio& audio() { return audio_; }
    const PacmanAudio& audio() const { return audio_; }
    PacmanInput& input() { return input_; }
    const PacmanInput& input() const { return input_; }
    RomSet& romSet() { return rom_set_; }
    const RomSet& romSet() const { return rom_set_; }
    InspectionHub& inspection() { return inspection_; }
    const InspectionHub& inspection() const { return inspection_; }
    TestingAPI& testing() { return testing_; }
    const TestingAPI& testing() const { return testing_; }

    // Exact in-memory mutable machine snapshots for AI branch experiments.
    // ROM/PROM contents are immutable and stay installed in the live machine;
    // snapshots are therefore only restorable into the same loaded emulator.
    EmulatorRuntimeStateSnapshot captureRuntimeStateSnapshot() const;
    bool restoreRuntimeStateSnapshot(const EmulatorRuntimeStateSnapshot& state);
    EmulatorStateSnapshot captureStateSnapshot() const;
    bool restoreStateSnapshot(const EmulatorStateSnapshot& state);

private:
    bool installRomSet(const RomSet& candidate, const std::string& sourceLabel, bool requireCanonicalCrc, std::string& error);
    static u64 PacmanTimingFrameCycles();
    static u64 PacmanTimingCyclesPerScanline();
    static int PacmanTimingHorizontalTotal();
    void initializeColdScheduler();
    void dispatchEventsAtCurrentCycle();
    void applyScheduledControlsAtCurrentCycle();
    void serviceWatchdogAtVblank();
    void resetMachineState(bool watchdogReset, bool coldPowerOn);

    Z80 cpu_;
    Bus bus_;
    PacmanVideo video_;
    PacmanAudio audio_;
    PacmanInput input_;
    RomSet rom_set_;
    InspectionHub inspection_;
    TestingAPI testing_;
    bool rom_loaded_;
    bool fast_headless_;

    // Board/master timeline. Unlike Z80::totalCycles(), this does not rewind on
    // RESET; the crystal/video timing continues while the CPU reset line is used.
    u64 machine_cycle_;
    u64 reset_epoch_cycle_;
    u64 frame_counter_;
    u64 next_scanline_cycle_;
    u64 next_vblank_cycle_;
    u64 next_frame_cycle_;
    int current_scanline_;
    bool vblank_active_;

    u64 last_watchdog_writes_;
    u32 watchdog_age_vblanks_;
    bool pending_watchdog_reset_;
    u64 watchdog_reset_count_;
    u64 soft_reset_count_;

    struct ScheduledControl {
        u64 cycle;
        TestControl control;
        bool pressed;
        u64 sequence;
    };
    std::vector<ScheduledControl> scheduled_controls_;
    u64 scheduled_control_sequence_;
    // Cached front timestamp. In normal gameplay there are no scheduled AI
    // inputs, so the T-state scheduler can compare one scalar instead of
    // touching std::vector millions of times per second.
    u64 next_scheduled_control_cycle_;
};

} // namespace pacman_core

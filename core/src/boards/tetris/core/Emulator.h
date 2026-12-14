#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/M6502.h"
#include "../video/TetrisVideo.h"
#include "../audio/TetrisAudio.h"
#include "../input/TetrisInput.h"
#include <string>
#include <vector>

namespace board_tetris {

class Emulator {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    bool romLoaded() const { return rom_loaded_; }
    void reset();
    void runFrame();
    void runFrames(u64 count);
    int stepInstruction();

    M6502& cpu() { return cpu_; }
    const M6502& cpu() const { return cpu_; }
    TetrisVideo& video() { return video_; }
    const TetrisVideo& video() const { return video_; }
    TetrisAudio& audio() { return audio_; }
    const TetrisAudio& audio() const { return audio_; }
    TetrisInput& input() { return input_; }
    const TetrisInput& input() const { return input_; }
    Bus& bus() { return bus_; }
    const Bus& bus() const { return bus_; }

    u64 machineCycles() const { return machine_cycle_; }
    u64 frameCounter() const { return frame_counter_; }
    int currentScanline() const { return current_scanline_; }
    u64 watchdogResetCount() const { return watchdog_reset_count_; }

private:
    static void cpuCycleThunk(void* user);
    void onCpuCycle();
    void resetMachine(bool coldPowerOn, bool preserveTimeline = false);
    void advanceBoard(int cycles);
    void scanlineEntered(int scanline);

    TetrisAudio audio_;
    TetrisInput input_;
    Bus bus_;
    M6502 cpu_;
    TetrisVideo video_;
    bool rom_loaded_;
    u64 machine_cycle_;
    u64 next_scanline_cycle_;
    u64 next_frame_cycle_;
    u64 frame_counter_;
    int current_scanline_;
    bool vblank_active_;
    bool irq_line_;
    bool watchdog_armed_;
    bool watchdog_pending_reset_;
    u64 watchdog_deadline_cycle_;
    u64 watchdog_reset_count_;
};

} // namespace board_tetris

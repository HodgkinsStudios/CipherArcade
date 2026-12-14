#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/ProfessorPacVideo.h"
#include "../audio/AstrocadeAudio.h"
#include "../input/ProfessorPacInput.h"
#include "../rom/RomSet.h"
#include <string>
namespace board_professorpacman {
class Emulator : public Z80TimingObserver {
public:
    Emulator();
    bool loadRomSet(const std::string& path, std::string& error);
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void powerCycle();
    int stepInstruction();
    void runFrame();
    void runFrames(u64 count);
    void onCpuTStates(int tstates) override;
    bool romLoaded() const { return rom_loaded_; }
    u64 frameCounter() const { return frame_counter_; }
    u64 masterTicks() const { return master_tick_; }
    Z80& cpu() { return cpu_; } const Z80& cpu() const { return cpu_; }
    Bus& bus() { return bus_; } const Bus& bus() const { return bus_; }
    ProfessorPacVideo& video() { return video_; } const ProfessorPacVideo& video() const { return video_; }
    AstrocadeAudio& audio() { return audio_; } const AstrocadeAudio& audio() const { return audio_; }
    ProfessorPacInput& input() { return input_; } const ProfessorPacInput& input() const { return input_; }
    RomSet& romSet() { return rom_set_; } const RomSet& romSet() const { return rom_set_; }
private:
    bool installRomSet(const RomSet& candidate, std::string& error);
    void resetDevices(bool cold);
    void rasterEvent();
    void clearScheduledIrq();
    Z80 cpu_; Bus bus_; ProfessorPacVideo video_; AstrocadeAudio audio_; ProfessorPacInput input_; RomSet rom_set_;
    bool rom_loaded_;
    u64 master_tick_;
    u64 next_scanline_tick_;
    u64 irq_clear_tick_;
    u64 frame_counter_;
    int scanline_event_;
    u64 last_watchdog_kicks_;
    u32 watchdog_age_vblanks_;
};
}

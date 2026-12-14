#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/MrDoVideo.h"
#include "../audio/MrDoAudio.h"
#include "../input/MrDoInput.h"
#include "../rom/RomSet.h"
#include <string>

namespace board_mrdo {

class Emulator : public Z80TimingObserver {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void powerCycle();
    int stepInstruction();
    void runFrame();
    void runFrames(u64 count);
    void onCpuTStates(int tstates) override;

    bool romLoaded() const { return rom_loaded_; }
    u64 frameCounter() const { return frame_counter_; }
    u64 machineCycle() const { return machine_cycle_; }
    int currentScanline() const { return scanline_; }
    int horizontalPixel() const { return hpos_; }

    Z80& cpu() { return cpu_; }
    const Z80& cpu() const { return cpu_; }
    Bus& bus() { return bus_; }
    const Bus& bus() const { return bus_; }
    MrDoVideo& video() { return video_; }
    const MrDoVideo& video() const { return video_; }
    MrDoAudio& audio() { return audio_; }
    const MrDoAudio& audio() const { return audio_; }
    MrDoInput& input() { return input_; }
    const MrDoInput& input() const { return input_; }
    const RomSet& romSet() const { return rom_set_; }

private:
    bool installRomSet(const RomSet& set, std::string& error);
    void resetMachine(bool cold);
    void advanceVideoCycles(int cpuCycles);
    void advanceRasterPixels(u64 pixels);

    Z80 cpu_;
    Bus bus_;
    MrDoVideo video_;
    MrDoAudio audio_;
    MrDoInput input_;
    RomSet rom_set_;
    bool rom_loaded_;
    u64 machine_cycle_;
    u64 frame_counter_;
    u64 pixel_phase_;
    int hpos_;
    int scanline_;
};

} // namespace board_mrdo

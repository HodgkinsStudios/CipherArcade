#pragma once
#include "Types.h"
#include "Timing.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/DonkeyKongVideo.h"
#include "../audio/DonkeyKongAudio.h"
#include "../input/DonkeyKongInput.h"
#include "../rom/EmbeddedDonkeyKongROM.h"
#include <string>
namespace board_donkeykong {
class Emulator : public Z80TimingObserver {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void powerCycle();
    int stepInstruction();
    void runFrame();
    void runFrames(u64 frames);
    void onCpuTStates(int tstates) override;
    int consumeCpuHold() override;
    bool romLoaded() const { return rom_loaded_; }
    u64 frameCounter() const { return frame_counter_; }
    u64 machineCycle() const { return machine_cycle_; }
    Z80& cpu() { return cpu_; } const Z80& cpu() const { return cpu_; }
    Bus& bus() { return bus_; } const Bus& bus() const { return bus_; }
    DonkeyKongVideo& video() { return video_; } const DonkeyKongVideo& video() const { return video_; }
    DonkeyKongAudio& audio() { return audio_; } const DonkeyKongAudio& audio() const { return audio_; }
    DonkeyKongInput& input() { return input_; } const DonkeyKongInput& input() const { return input_; }
private:
    void softResetFromWatchdog();
    void advanceMachineTime(int clocks);
    void handleFrameBoundary();
    void captureScanline(int rawScanline);
    Z80 cpu_;
    Bus bus_;
    DonkeyKongVideo video_;
    DonkeyKongAudio audio_;
    DonkeyKongInput input_;
    EmbeddedDonkeyKongRomSet rom_;
    bool rom_loaded_;
    u64 machine_cycle_;
    u64 frame_counter_;
    u64 next_vblank_cycle_;
    u64 next_frame_cycle_;
    u64 next_scanline_capture_cycle_;
    int next_scanline_index_;
};
} // namespace board_donkeykong

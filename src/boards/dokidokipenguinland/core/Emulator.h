#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/DokiVideo.h"
#include "../audio/DokiAudio.h"
#include "../input/DokiInput.h"
#include <string>

namespace board_dokidokipenguinland {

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
    u64 machineCycle() const { return machine_cycle_; }
    u64 masterTick() const { return master_tick_; }
    u64 frameCounter() const { return frame_counter_; }
    unsigned rawScanline() const { return raw_scanline_; }

    Z80& cpu() { return cpu_; }
    const Z80& cpu() const { return cpu_; }
    Bus& bus() { return bus_; }
    const Bus& bus() const { return bus_; }
    DokiVideo& video() { return video_; }
    const DokiVideo& video() const { return video_; }
    DokiAudio& audio() { return audio_; }
    const DokiAudio& audio() const { return audio_; }
    DokiInput& input() { return input_; }
    const DokiInput& input() const { return input_; }

private:
    void initializeScheduler();
    void dispatchEventsThrough(u64 targetMasterTick);

    Z80 cpu_;
    Bus bus_;
    DokiVideo video_;
    DokiAudio audio_;
    DokiInput input_;
    bool rom_loaded_;
    u64 machine_cycle_;
    u64 master_tick_;
    u64 frame_counter_;
    u64 next_vdp_event_master_tick_;
    u64 next_frame_master_tick_;
    unsigned raw_scanline_;
};

} // namespace board_dokidokipenguinland

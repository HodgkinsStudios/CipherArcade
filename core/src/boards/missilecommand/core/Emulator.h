#pragma once
#include "Types.h"
#include "Timing.h"
#include "../cpu/M6502.h"
#include "../video/MissileVideo.h"
#include "../audio/PokeyAudio.h"
#include "../input/MissileInput.h"
#include <array>
#include <string>

namespace board_missilecommand {

class Emulator : public M6502Bus {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void runFrame();
    bool romLoaded() const { return rom_loaded_; }

    M6502& cpu() { return cpu_; }
    const M6502& cpu() const { return cpu_; }
    MissileVideo& video() { return video_; }
    const MissileVideo& video() const { return video_; }
    PokeyAudio& audio() { return audio_; }
    const PokeyAudio& audio() const { return audio_; }
    MissileInput& input() { return input_; }
    const MissileInput& input() const { return input_; }

    u64 frameCounter() const { return frame_counter_; }
    int physicalScanline() const { return physical_scanline_; }
    int effectiveV() const;
    bool flipped() const { return flipscreen_; }
    u64 watchdogResetCount() const { return watchdog_reset_count_; }
    u64 watchdogKickCount() const { return watchdog_kick_count_; }

    // M6502Bus
    u8 read6502(u16 address, bool opcodeFetch) override;
    void write6502(u16 address, u8 value) override;
    void tick6502Cycle() override;
    bool irqLine() const override { return irq_pin_; }
    int consumeWaitStates() override { int w=wait_states_; wait_states_=0; return w; }

    bool saveFramebufferPPM(const std::string& path, std::string& error) const;

private:
    void coldResetMachine();
    void watchdogResetMachine();
    void onScanlineStart(int physical);
    void onScanlineComplete(int physical);
    bool madselActive();
    void armMadselIfNeeded(u8 data, bool opcodeFetch);
    u8 madselRead(u16 offset);
    void madselWrite(u16 offset, u8 data);
    u8 mappedRead(u16 address);
    void mappedWrite(u16 address, u8 value);
    bool hdir() const;
    bool vdir() const;

    M6502 cpu_;
    MissileVideo video_;
    PokeyAudio audio_;
    MissileInput input_;
    std::array<u8,0x8000> rom_;
    std::array<u8,0x20> write_prom_;
    bool rom_loaded_;

    u64 frame_counter_;
    u64 master_cycle_in_frame_;
    int physical_scanline_;
    bool ctrld_;
    bool flipscreen_;
    bool irq_state_;
    bool irq_pin_;
    bool madsel_armed_;
    u64 madsel_load_cycle_;
    int wait_states_;
    int watchdog_vblanks_;
    bool watchdog_reset_pending_;
    u64 watchdog_reset_count_;
    u64 watchdog_kick_count_;
};

} // namespace board_missilecommand

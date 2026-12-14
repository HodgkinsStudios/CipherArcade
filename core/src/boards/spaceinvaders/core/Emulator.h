#pragma once
#include "Types.h"
#include "../cpu/Intel8080.h"
#include "../video/SpaceInvadersVideo.h"
#include "../audio/SpaceInvadersAudio.h"
#include "../input/SpaceInvadersInput.h"
#include <array>
#include <string>
namespace invemu {
class Emulator : public Intel8080Bus {
public:
    Emulator();
    bool loadVerifiedMemory(const std::array<u8,0x6000>& data, std::string& error);
    void reset();
    int stepInstruction();
    void runFrame(); void runFrames(u64 count);
    bool romLoaded() const { return rom_loaded_; }
    u64 frameCounter() const { return frame_counter_; }
    u64 machineCycle() const { return machine_cycle_; }
    const Intel8080& cpu() const { return cpu_; }
    SpaceInvadersVideo& video(){ return video_; } const SpaceInvadersVideo& video() const { return video_; }
    SpaceInvadersAudio& audio(){ return audio_; } const SpaceInvadersAudio& audio() const { return audio_; }
    SpaceInvadersInput& input(){ return input_; } const SpaceInvadersInput& input() const { return input_; }
    const std::array<u8,0x6000>& memory() const { return memory_; }
    u64 watchdogResets() const { return watchdog_resets_; }
    u8 readMemory(u16 address) override;
    void writeMemory(u16 address,u8 value) override;
    u8 readPort(u8 port) override;
    void writePort(u8 port,u8 value) override;
private:
    void resetMachine(); void watchdogReset(); void serviceTimedEvents();
    std::array<u8,0x6000> memory_;
    Intel8080 cpu_; SpaceInvadersVideo video_; SpaceInvadersAudio audio_; SpaceInvadersInput input_;
    bool rom_loaded_; u64 machine_cycle_,frame_counter_,next_interrupt_cycle_; int interrupt_phase_;
    u64 watchdog_deadline_cycle_,watchdog_resets_;
    u16 shift_data_; u8 shift_amount_,sound3_,sound5_; bool flip_screen_;
};
}

#pragma once
// Created by Jacob Hodgkins
#include "Types.h"
#include "Timing.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/DonkeyKong3Video.h"
#include "../audio/DonkeyKong3Audio.h"
#include "../input/DonkeyKongInput.h"
#include "../rom/EmbeddedDonkeyKong3ROM.h"
#include <string>
namespace board_donkeykong3 {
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
    bool romLoaded() const{return rom_loaded_;}
    u64 frameCounter() const{return frame_counter_;}
    u64 machineCycle() const{return machine_cycle_;}
    Z80& cpu(){return cpu_;} const Z80& cpu()const{return cpu_;}
    Bus& bus(){return bus_;} const Bus& bus()const{return bus_;}
    DonkeyKong3Video& video(){return video_;} const DonkeyKong3Video& video()const{return video_;}
    DonkeyKong3Audio& audio(){return audio_;} const DonkeyKong3Audio& audio()const{return audio_;}
    DonkeyKongInput& input(){return input_;} const DonkeyKongInput& input()const{return input_;}
private:
    void advanceMachineTime(int clocks);
    void captureScanline(int raw);
    Z80 cpu_; Bus bus_; DonkeyKong3Video video_; DonkeyKong3Audio audio_; DonkeyKongInput input_; EmbeddedDonkeyKong3RomSet rom_;
    bool rom_loaded_; u64 machine_cycle_,frame_counter_,next_vblank_cycle_,next_frame_cycle_,next_scanline_capture_cycle_;
    int next_scanline_index_; bool main_nmi_line_asserted_;
};
}

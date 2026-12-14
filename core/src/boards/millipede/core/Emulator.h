// Created by Jacob Hodgkins
#pragma once
#include "Types.h"
#include "Bus.h"
#include "Timing.h"
#include "../cpu/M6502.h"
#include "../video/MillipedeVideo.h"
#include "../audio/MillipedeAudio.h"
#include "../input/MillipedeInput.h"
#include "../rom/RomSet.h"
#include <string>

namespace board_millipede {
class Emulator {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void powerCycle();
    int stepInstruction();
    void runFrame();
    void runFrames(u64 count);
    bool loadEaromFile(const std::string& path,std::string& error);
    bool saveEaromFile(const std::string& path,std::string& error)const;

    bool romLoaded()const{return rom_loaded_;}
    u64 machineCycle()const{return machine_cycle_;}
    u64 frameCounter()const{return frame_counter_;}
    M6502& cpu(){return cpu_;} const M6502& cpu()const{return cpu_;}
    Bus& bus(){return bus_;} const Bus& bus()const{return bus_;}
    MillipedeVideo& video(){return video_;} const MillipedeVideo& video()const{return video_;}
    MillipedeAudio& audio(){return audio_;} const MillipedeAudio& audio()const{return audio_;}
    MillipedeInput& input(){return input_;} const MillipedeInput& input()const{return input_;}
private:
    void resetState(bool cold);
    void advanceBoard(int cycles);
    void scanlineEvent(int line);
    void vblankEvent();

    M6502 cpu_;
    Bus bus_;
    MillipedeVideo video_;
    MillipedeAudio audio_;
    MillipedeInput input_;
    RomSet roms_;
    bool rom_loaded_;
    bool irq_line_;
    u64 machine_cycle_,frame_counter_,next_scanline_cycle_,next_frame_cycle_;
    int scanline_;
    u64 last_watchdog_writes_;
    int watchdog_vblanks_;
};
}

// Created by Jacob Hodgkins.
#pragma once
#include "Types.h"
#include "Bus.h"
#include "Timing.h"
#include "../cpu/Z80.h"
#include "../video/GalaxianVideo.h"
#include "../audio/GalaxianAudio.h"
#include "../input/GalaxianInput.h"
#include <string>
namespace board_galaxian {
class Emulator : public Z80TimingObserver {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void runFrame();
    void onCpuTStates(int tstates) override;
    bool romLoaded() const {return rom_loaded_;}
    GalaxianVideo& video(){return video_;} const GalaxianVideo& video()const{return video_;}
    GalaxianAudio& audio(){return audio_;} const GalaxianAudio& audio()const{return audio_;}
    GalaxianInput& input(){return input_;} const GalaxianInput& input()const{return input_;}
    Z80& cpu(){return cpu_;} const Z80& cpu()const{return cpu_;}
    Bus& bus(){return bus_;} const Bus& bus()const{return bus_;}
    u64 frameCounter()const{return frame_counter_;}
    bool nmiLineAsserted() const { return nmi_line_asserted_; }
private:
    void coldReset(bool clearRam);
    void finishScanline(int line);
    Z80 cpu_; Bus bus_; GalaxianVideo video_; GalaxianAudio audio_; GalaxianInput input_;
    bool rom_loaded_; u64 machine_cycle_,frame_counter_,next_scanline_cycle_; int scanline_;
    u64 last_watchdog_reads_; int watchdog_age_; bool nmi_line_asserted_;
};
}

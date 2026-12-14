#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/KingBallVideo.h"
#include "../audio/KingBallAudio.h"
#include "../audio/KingBallSoundBus.h"
#include "../input/KingBallInput.h"
#include "../rom/KingBallROMSet.h"
#include <string>
namespace board_kingballoon {
class Emulator:public Z80TimingObserver{
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset(); void powerCycle();
    int stepInstruction(); void runFrame(); void runFrames(u64 n);
    void onCpuTStates(int tstates) override;
    bool romLoaded()const{return rom_loaded_;}
    u64 frameCounter()const{return frame_counter_;} u64 machineCycle()const{return machine_cycle_;}
    Z80& cpu(){return cpu_;} const Z80& cpu()const{return cpu_;}
    Z80& soundCpu(){return sound_cpu_;} const Z80& soundCpu()const{return sound_cpu_;}
    Bus& bus(){return bus_;} const Bus& bus()const{return bus_;}
    KingBallVideo& video(){return video_;} const KingBallVideo& video()const{return video_;}
    KingBallAudio& audio(){return audio_;} const KingBallAudio& audio()const{return audio_;}
    KingBallInput& input(){return input_;} const KingBallInput& input()const{return input_;}
private:
    bool install(const KingBallROMSet& set,std::string& error);
    void advanceDevices(u64 cycles); void processEvents(); void serviceVblank(); void serviceVideoScanline();
    Z80 cpu_,sound_cpu_; Bus bus_; KingBallSoundBus sound_bus_; KingBallVideo video_; KingBallAudio audio_; KingBallInput input_; KingBallROMSet rom_set_;
    bool rom_loaded_;u64 machine_cycle_,frame_counter_,next_vblank_,next_scanline_,last_watchdog_reads_;unsigned watchdog_age_;
    int next_scanline_y_;
    s64 sound_credit_;
};
}

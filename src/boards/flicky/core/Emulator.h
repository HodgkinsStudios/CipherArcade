#pragma once
#include "Types.h"
#include "../cpu/Z80.h"
#include "Bus.h"
#include "../video/FlickyVideo.h"
#include "../audio/FlickyAudio.h"
#include "../input/FlickyInput.h"
#include "../rom/RomSet.h"
#include <string>
namespace board_flicky {
class Emulator : public Z80TimingObserver {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void runFrame();
    int stepInstruction();
    void onCpuTStates(int tstates);
    bool romLoaded()const{return rom_loaded_;}
    u64 frameCounter()const{return frame_counter_;}
    u64 machineCycle()const{return machine_cycle_;}
    Z80& cpu(){return main_cpu_;} const Z80& cpu()const{return main_cpu_;}
    Z80& soundCpu(){return sound_cpu_;} const Z80& soundCpu()const{return sound_cpu_;}
    Bus& bus(){return bus_;} const Bus& bus() const { return bus_; }
    FlickyVideo& video(){return video_;} const FlickyVideo& video()const{return video_;}
    FlickyAudio& audio(){return audio_;} const FlickyAudio& audio()const{return audio_;}
    FlickyInput& input(){return input_;} const FlickyInput& input()const{return input_;}
private:
    bool install(const RomSet&,std::string& error);
    void resetMachine(bool cold);
    void syncSound();
    void dispatchUntil(u64 target);
    Z80 main_cpu_,sound_cpu_;
    Bus bus_; SoundBus sound_bus_;
    FlickyVideo video_; FlickyAudio audio_; FlickyInput input_; RomSet rom_;
    bool rom_loaded_;
    u64 machine_cycle_,frame_counter_,next_vblank_,next_frame_,next_sound_irq_;
};
}

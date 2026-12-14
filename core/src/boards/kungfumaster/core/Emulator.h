#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/M62Video.h"
#include "../audio/IremM62Audio.h"
#include "../input/M62Input.h"
#include "../rom/RomSet.h"
#include <string>
namespace board_kungfumaster {
class Emulator:public Z80TimingObserver {
public:
 Emulator();
 bool loadEmbeddedRomSet(std::string& error);
 void reset();
 int stepInstruction(); void runFrame(); void runFrames(u64 n);
 void onCpuTStates(int tstates) override;
 bool romLoaded()const{return rom_loaded_;} u64 frameCounter()const{return frame_counter_;} u64 machineCycle()const{return machine_cycle_;}
 Z80& cpu(){return cpu_;} const Z80& cpu()const{return cpu_;}
 Bus& bus(){return bus_;} const Bus& bus()const{return bus_;}
 M62Video& video(){return video_;} const M62Video& video()const{return video_;}
 IremM62Audio& audio(){return audio_;} const IremM62Audio& audio()const{return audio_;}
 M62Input& input(){return input_;} const M62Input& input()const{return input_;}
private:
 Z80 cpu_;Bus bus_;M62Video video_;IremM62Audio audio_;M62Input input_;RomSet rom_set_;
 bool rom_loaded_;u64 machine_cycle_,frame_counter_,cycle_in_frame_;bool vblank_irq_fired_;
};
}

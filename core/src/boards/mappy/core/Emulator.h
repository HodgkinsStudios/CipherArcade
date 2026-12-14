// Created by Jacob Hodgkins
#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/M6809.h"
#include "../video/MappyVideo.h"
#include "../audio/MappyAudio.h"
#include "../input/MappyInput.h"
#include "../rom/RomSet.h"
#include <string>

namespace board_mappy {

struct EmulatorRuntimeStateSnapshot {
    bool rom_loaded;
    M6809State main_cpu;
    M6809State sub_cpu;
    BusStateSnapshot bus;
    MappyAudioCoreStateSnapshot audio;
    MappyInputStateSnapshot input;
    u64 frame_counter;
    u64 last_watchdog_writes;
    u32 watchdog_age_vblanks;
    u64 main_deadline;
    u64 sub_deadline;
};

struct EmulatorStateSnapshot {
    EmulatorRuntimeStateSnapshot runtime;
    MappyVideoStateSnapshot video;
    MappyAudioStateSnapshot audio;
};

class Emulator {
public:
 Emulator();
 bool loadEmbeddedRomSet(std::string&error);
 void reset();
 void powerCycle(){reset();}
 void runFrame();
 void runFrames(u64 n){while(n--)runFrame();}
 bool romLoaded()const{return loaded_;}
 u64 frameCounter()const{return frames_;}
 // Mappy's ideal board timeline at frame boundaries. This remains independent
 // from instruction-boundary overshoot in either 6809.
 u64 machineCycle() const { return main_deadline_; }
 MappyVideo& video(){return video_;}
 const MappyVideo& video()const{return video_;}
 MappyAudio& audio(){return audio_;}
 const MappyAudio&audio()const{return audio_;}
 MappyInput& input(){return input_;}
 const MappyInput& input()const{return input_;}
 M6809& mainCpu(){return main_;}
 const M6809& mainCpu()const{return main_;}
 M6809& subCpu(){return sub_;}
 const M6809& subCpu()const{return sub_;}
 Bus& bus(){return bus_;}
 const Bus&bus()const{return bus_;}

 EmulatorRuntimeStateSnapshot captureRuntimeStateSnapshot() const;
 bool restoreRuntimeStateSnapshot(const EmulatorRuntimeStateSnapshot& state);
 EmulatorStateSnapshot captureStateSnapshot() const;
 bool restoreStateSnapshot(const EmulatorStateSnapshot& state);

private:
 void runCpuTo(M6809&cpu,u64 target);
 RomSet rom_;
 M6809 main_,sub_;
 Bus bus_;
 MappyVideo video_;
 MappyAudio audio_;
 MappyInput input_;
 bool loaded_;
 u64 frames_;
 u64 last_watchdog_;
 unsigned watchdog_age_;
 u64 main_deadline_,sub_deadline_;
};
} // namespace board_mappy

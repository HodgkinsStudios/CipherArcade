// Created by Jacob Hodgkins

#pragma once
#include "Types.h"
#include "Timing.h"
#include "Bus.h"
#include "../cpu/M6809.h"
#include "../video/DigDug2Video.h"
#include "../audio/Namco15xxAudio.h"
#include "../input/DigDug2Input.h"
#include "../rom/RomSet.h"
#include <string>
namespace board_digdugii {
class Emulator {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string&error);
    void reset();
    void runFrame();
    void runFrames(u64 n){while(n--)runFrame();}
    bool romLoaded()const{return romLoaded_;}
    u64 frameCounter()const{return frameCounter_;}
    u64 machineCycle()const{return machineCycle_;}
    u64 maxActiveCpuSkew()const{return maxActiveCpuSkew_;}
    u64 lastVideoSnapshotCycle()const{return lastVideoSnapshotCycle_;}
    M6809&mainCpu(){return mainCpu_;}M6809&subCpu(){return subCpu_;}
    const M6809&mainCpu()const{return mainCpu_;}const M6809&subCpu()const{return subCpu_;}
    DigDug2Video&video(){return video_;}const DigDug2Video&video()const{return video_;}
    Namco15xxAudio&audio(){return audio_;}const Namco15xxAudio&audio()const{return audio_;}
    DigDug2Input&input(){return input_;}const DigDug2Input&input()const{return input_;}
    const DigDug2Bus&bus()const{return bus_;}
private:
    DigDug2RomSet rom_;Namco15xxAudio audio_;DigDug2Input input_;DigDug2Bus bus_;M6809 mainCpu_,subCpu_;DigDug2Video video_;
    bool romLoaded_,lastSubReset_;u64 frameCounter_,machineCycle_;u64 mainCycle_,subCycle_,maxActiveCpuSkew_,lastVideoSnapshotCycle_;
    void runUntil(u64 target);
};
}

// Created by Jacob Hodgkins
#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/M6809.h"
#include "../video/SuperPacVideo.h"
#include "../audio/SuperPacAudio.h"
#include "../input/SuperPacInput.h"
#include "../rom/RomSet.h"
#include <string>
namespace board_pacpal {
class Emulator {
public:
 Emulator();bool loadEmbeddedRomSet(std::string&error);void reset();void runFrame();void runFrames(u64 n){while(n--)runFrame();}
 bool romLoaded()const{return loaded_;}u64 frameCounter()const{return frames_;}
 SuperPacVideo&video(){return video_;}const SuperPacVideo&video()const{return video_;}
 SuperPacAudio&audio(){return audio_;}const SuperPacAudio&audio()const{return audio_;}
 SuperPacInput&input(){return input_;}const SuperPacInput&input()const{return input_;}
 M6809&mainCpu(){return main_;}M6809&subCpu(){return sub_;}Bus&bus(){return bus_;}const Bus&bus()const{return bus_;}
private:
 void runMainTo(u64 target);
 void runSubTo(u64 target);
 RomSet rom_;M6809 main_,sub_;Bus bus_;SuperPacVideo video_;SuperPacAudio audio_;SuperPacInput input_;bool loaded_;u64 frames_,last_watchdog_;unsigned watchdog_age_;u64 main_deadline_,sub_deadline_;
};
}

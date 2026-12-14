// Created by Jacob Hodgkins
#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/M6502.h"
#include "../rom/RomSet.h"
#include "../input/CentipedeInput.h"
#include "../video/CentipedeVideo.h"
#include "../audio/CentipedeAudio.h"
#include "../audio/Pokey.h"
#include <string>
namespace board_centipede {
class Emulator {public:Emulator();bool loadEmbeddedRomSet(std::string& error);bool loadEaromFile(const std::string& path,std::string& error);bool saveEaromFile(const std::string& path,std::string& error)const;void reset();void runFrame();void runFrames(u64 n);int stepInstruction();bool romLoaded()const{return loaded_;}CentipedeInput& input(){return input_;}CentipedeVideo& video(){return video_;}const CentipedeVideo& video()const{return video_;}CentipedeAudio& audio(){return audio_;}const M6502& cpu()const{return cpu_;}u64 frameCounter()const{return frames_;}u64 machineCycles()const{return machineCycles_;}u64 watchdogKicks()const{return bus_.watchdogKicks();}u64 watchdogResets()const{return watchdogResets_;}u64 in1Reads()const{return bus_.in1Reads();}u64 in1ActiveReads()const{return bus_.in1ActiveReads();}u8 ramAt(unsigned a)const{return a<0x800?bus_.ram()[a]:0xff;}
private:void dispatchIrqForScanline(int scan);RomSet rom_;Bus bus_;M6502 cpu_;CentipedeInput input_;CentipedeVideo video_;CentipedeAudio audio_;Pokey pokey_;bool loaded_=false;u64 frames_=0,machineCycles_=0;int watchdogFrames_=0;u64 watchdogResets_=0;}; }

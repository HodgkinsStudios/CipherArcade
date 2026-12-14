#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/M68000.h"
#include "../cpu/Z80.h"
#include "../video/RainbowVideo.h"
#include "../audio/RainbowAudio.h"
#include "../input/RainbowInput.h"
#include "../rom/RomSet.h"
#include <string>
namespace board_rainbowislands {
class Emulator {
public:
 Emulator(); bool loadEmbeddedRomSet(std::string& error); void reset(); void runFrame(); void runFrames(u64 n){while(n--)runFrame();}
 bool romLoaded()const{return loaded_;} M68000& mainCpu(){return main_;} const M68000& mainCpu()const{return main_;} Z80& cpu(){return sound_;} const Z80& cpu()const{return sound_;}
 Bus& bus(){return bus_;} const Bus& bus()const{return bus_;} RainbowVideo& video(){return video_;} const RainbowVideo& video()const{return video_;} RainbowAudio& audio(){return audio_;} const RainbowAudio& audio()const{return audio_;} RainbowInput& input(){return input_;} const RainbowInput& input()const{return input_;}
 u64 frameCounter()const{return frames_;}
private:
 RainbowRomSet rom_; Bus bus_; M68000 main_; Z80 sound_; RainbowVideo video_; RainbowAudio audio_; RainbowInput input_; bool loaded_;u64 frames_,main_rem_,sound_rem_,main_nominal_cycles_,sound_nominal_cycles_;
};
}

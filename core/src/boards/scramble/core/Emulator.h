#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/ScrambleVideo.h"
#include "../audio/ScrambleAudio.h"
#include "../input/ScrambleInput.h"
#include "../rom/RomSet.h"
#include <string>

namespace board_scramble {
class Emulator : public Z80TimingObserver {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset(); void runFrame(); int stepInstruction();
    bool romLoaded()const{return rom_loaded_;}
    ScrambleVideo& video(){return video_;} const ScrambleVideo& video()const{return video_;}
    ScrambleAudio& audio(){return audio_;} const ScrambleAudio& audio()const{return audio_;}
    ScrambleInput& input(){return input_;} const ScrambleInput& input()const{return input_;}
    Z80& cpu(){return mainCpu_;} const Z80& cpu()const{return mainCpu_;}
    const Z80& soundCpu()const{return soundCpu_;}
    u64 frameCounter()const{return frameCounter_;} u64 machineCycles()const{return machineCycles_;}
    u32 watchdogVblanksRemaining()const{return watchdogVblanksRemaining_;}
    bool watchdogExpired()const{return watchdogExpired_;}
    void onCpuTStates(int tstates) override;
private:
    void synchronizeSound(); void finishFrame();
    void serviceWatchdog(); void watchdogReset();
    RomSet rom_; MainBus mainBus_; SoundBus soundBus_; Z80 mainCpu_,soundCpu_; ScrambleVideo video_; ScrambleAudio audio_; ScrambleInput input_;
    bool rom_loaded_; u64 machineCycles_,frameCounter_,nextFrameCycle_;
    u32 watchdogVblanksRemaining_; bool watchdogExpired_;
};
} // namespace board_scramble

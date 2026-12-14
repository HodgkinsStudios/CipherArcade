#pragma once
#include "Types.h"
#include "McrBus.h"
#include "SsioBus.h"
#include "Z80CTC.h"
#include "../cpu/Z80.h"
#include "../video/McrVideo.h"
#include "../audio/SsioAudio.h"
#include "../input/TapperInput.h"
#include <string>
#include <vector>
namespace board_tapper {
class Emulator : public Z80TimingObserver {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset(); void powerCycle();
    bool loadNvram(const std::vector<u8>& data){return bus_.loadNvram(data.data(),data.size());}
    void copyNvram(std::vector<u8>& out) const {const auto& n=bus_.nvram();out.assign(n.begin(),n.end());}
    void clearNvram(){bus_.clearNvram();}
    int stepInstruction(); void runFrame(); void runFrames(u64 n){while(n--)runFrame();}
    void onCpuTStates(int tstates) override;
    bool romLoaded()const{return loaded_;} u64 frameCounter()const{return frame_;}u64 machineCycle()const{return mainCycles_;} u64 watchdogWrites()const{return bus_.watchdogWrites();}
    Z80& cpu(){return maincpu_;} const Z80& cpu()const{return maincpu_;}
    Z80& soundCpu(){return soundcpu_;} const Z80& soundCpu()const{return soundcpu_;}
    McrVideo& video(){return video_;}const McrVideo& video()const{return video_;}
    SsioAudio& audio(){return audio_;}const SsioAudio& audio()const{return audio_;}
    TapperInput& input(){return input_;}const TapperInput& input()const{return input_;}
private:
    Z80 maincpu_,soundcpu_;McrBus bus_;SsioBus ssio_;Z80CTC ctc_;McrVideo video_;SsioAudio audio_;TapperInput input_;
    bool loaded_;u64 mainCycles_,soundCycles_,frame_;u64 nextHalfFrame_;u64 lastWatchdogWrites_;unsigned watchdogVblanks_;
    void coldReset(bool cold);void syncSound();void updateMainIrq();void updateWatchdog();
};
}

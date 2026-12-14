#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedScrambleROM.h"

namespace board_scramble {
Emulator::Emulator():rom_loaded_(false),machineCycles_(0),frameCounter_(0),nextFrameCycle_(ScrambleTiming::MainCyclesPerFrame),watchdogVblanksRemaining_(ScrambleTiming::WatchdogVblanks),watchdogExpired_(false){
    mainCpu_.connectBus(&mainBus_); mainCpu_.connectTimingObserver(this); soundCpu_.connectBus(&soundBus_);
    mainBus_.connect(&input_,&audio_,&soundCpu_); soundBus_.connect(&audio_,&soundCpu_,&mainBus_);
}
bool Emulator::loadEmbeddedRomSet(std::string& error){if(!loadEmbeddedScrambleROM(rom_,error))return false;mainBus_.setROM(rom_.mainRom());soundBus_.setROM(rom_.soundRom());video_.setROM(rom_.gfxRom(),rom_.colorProm());rom_loaded_=true;reset();return true;}
void Emulator::reset(){
    // Reset emulated devices only. The control panel is external hardware, so a
    // machine reset must not synthesize key/button releases; held inputs remain held.
    mainCpu_.reset();soundCpu_.reset();audio_.reset();mainBus_.reset(true);soundBus_.reset(true);
    video_.setROM(rom_.gfxRom(),rom_.colorProm());machineCycles_=0;frameCounter_=0;nextFrameCycle_=ScrambleTiming::MainCyclesPerFrame;
    watchdogVblanksRemaining_=ScrambleTiming::WatchdogVblanks;watchdogExpired_=false;
    video_.render(mainBus_.videoRam(),mainBus_.attributes(),mainBus_.spriteRam(),mainBus_.bulletRam(),false,false,false,false,0);
}
void Emulator::onCpuTStates(int t){
    if(t<=0)return;
    // A watchdog read is sampled at the end of its Z80 bus cycle. If it happened
    // before this timing chunk, apply it before a VBLANK crossed by this chunk.
    if(!watchdogExpired_ && mainBus_.consumeWatchdogKick())
        watchdogVblanksRemaining_=ScrambleTiming::WatchdogVblanks;
    machineCycles_+=static_cast<u64>(t);audio_.tickMainCycles(t);synchronizeSound();
    while(machineCycles_>=nextFrameCycle_){finishFrame();nextFrameCycle_+=ScrambleTiming::MainCyclesPerFrame;}
}
void Emulator::synchronizeSound(){const u64 target=ScrambleTiming::soundCyclesForMainCycles(machineCycles_);while(soundCpu_.totalCycles()<target)soundCpu_.step();}
void Emulator::finishFrame(){
    synchronizeSound();
    if(mainBus_.nmiEnabled())mainCpu_.requestNmi();
    video_.render(mainBus_.videoRam(),mainBus_.attributes(),mainBus_.spriteRam(),mainBus_.bulletRam(),mainBus_.flipX(),mainBus_.flipY(),mainBus_.starsEnabled(),mainBus_.backgroundEnabled(),frameCounter_);
    ++frameCounter_;
    // The hardware/reference watchdog counts VBLANK edges, not elapsed seconds.
    if(!watchdogExpired_ && watchdogVblanksRemaining_>0 && --watchdogVblanksRemaining_==0)
        watchdogExpired_=true;
}
void Emulator::watchdogReset(){
    // The configured 8-VBLANK watchdog schedules a soft reset on expiry. A
    // watchdog-triggered soft reset resets devices but does not represent a
    // power cycle, so preserve board RAM while resetting CPUs/I/O/audio.
    mainCpu_.reset();soundCpu_.reset();audio_.reset();mainBus_.reset(false);soundBus_.reset(false);
    machineCycles_=0;nextFrameCycle_=ScrambleTiming::MainCyclesPerFrame;
    watchdogVblanksRemaining_=ScrambleTiming::WatchdogVblanks;watchdogExpired_=false;
    video_.render(mainBus_.videoRam(),mainBus_.attributes(),mainBus_.spriteRam(),mainBus_.bulletRam(),false,false,false,false,frameCounter_);
}
void Emulator::serviceWatchdog(){
    // Once expiry schedules a soft reset, a later access in the same instruction
    // must not cancel it. Otherwise an ordinary read reloads the 8-VBLANK count.
    if(watchdogExpired_){watchdogReset();return;}
    if(mainBus_.consumeWatchdogKick())watchdogVblanksRemaining_=ScrambleTiming::WatchdogVblanks;
}
int Emulator::stepInstruction(){if(!rom_loaded_)return 0;int t=mainCpu_.step();serviceWatchdog();return t;}
void Emulator::runFrame(){if(!rom_loaded_)return;u64 target=frameCounter_+1;while(frameCounter_<target)stepInstruction();}
} // namespace board_scramble

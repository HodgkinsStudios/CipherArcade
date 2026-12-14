#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedKingBallROM.h"
namespace board_kingballoon {
Emulator::Emulator():rom_loaded_(false),machine_cycle_(0),frame_counter_(0),next_vblank_(KingBallTiming::VblankStartCycle),next_scanline_(u64(KingBallTiming::VisibleYStart)*KingBallTiming::MainCyclesPerScanline),last_watchdog_reads_(0),watchdog_age_(0),next_scanline_y_(KingBallTiming::VisibleYStart),sound_credit_(0){
    cpu_.connectBus(&bus_);cpu_.connectTimingObserver(this);sound_cpu_.connectBus(&sound_bus_);sound_cpu_.connectTimingObserver(0);
    bus_.connect(&video_,&audio_,&input_,&sound_bus_,&cpu_);sound_bus_.connect(&audio_);
}
bool Emulator::install(const KingBallROMSet& set,std::string& error){
    if(!set.validate(error))return false;
    if(!bus_.installProgramROM(set.programROM())){error="Internal error installing King & Balloon main program ROM.";return false;}
    if(!sound_bus_.installROM(set.soundROM())){error="Internal error installing King & Balloon speech ROM.";return false;}
    rom_set_=set;video_.setGraphicsROM(set.graphicsROM());video_.setColorPROM(set.colorPROM());rom_loaded_=true;powerCycle();error.clear();return true;
}
bool Emulator::loadEmbeddedRomSet(std::string& error){KingBallROMSet s;if(!loadEmbeddedKingBallROM(s,error))return false;return install(s,error);}
void Emulator::powerCycle(){
    cpu_.reset();sound_cpu_.reset();bus_.powerOnReset();sound_bus_.powerOnReset();video_.reset();audio_.reset();input_.reset();
    machine_cycle_=frame_counter_=0;next_vblank_=KingBallTiming::VblankStartCycle;next_scanline_=u64(KingBallTiming::VisibleYStart)*KingBallTiming::MainCyclesPerScanline;next_scanline_y_=KingBallTiming::VisibleYStart;last_watchdog_reads_=bus_.watchdogReads();watchdog_age_=0;sound_credit_=0;
    if(rom_loaded_){video_.render(bus_.videoRam(),bus_.objectRam());video_.beginFrame();}
}
void Emulator::reset(){
    cpu_.reset();sound_cpu_.reset();bus_.reset();sound_bus_.reset();audio_.reset();input_.releaseMomentaryInputs();
    last_watchdog_reads_=bus_.watchdogReads();watchdog_age_=0;sound_credit_=0;
}
void Emulator::advanceDevices(u64 c){
    if(!c) return;
    audio_.tickMainCycles(int(c));
    // Exact rational scheduler: 2.5 MHz speech CPU against 3.072 MHz main CPU.
    sound_credit_+=s64(c*KingBallTiming::SoundCpuClockHz);
    while(sound_credit_>=s64(KingBallTiming::MainCpuClockHz)){
        const int t=sound_cpu_.step(); if(t<=0)break;
        sound_credit_-=s64(u64(t)*KingBallTiming::MainCpuClockHz);
    }
    machine_cycle_+=c;
}
void Emulator::serviceVblank(){
    if(bus_.irqEnabled())cpu_.requestNmi();
    const u64 reads=bus_.watchdogReads();if(reads!=last_watchdog_reads_){last_watchdog_reads_=reads;watchdog_age_=0;}else if(++watchdog_age_>=KingBallTiming::WatchdogVblanks){cpu_.reset();sound_cpu_.reset();bus_.reset();sound_bus_.reset();watchdog_age_=0;}
    next_vblank_+=KingBallTiming::MainCyclesPerFrame;
}
void Emulator::serviceVideoScanline(){
    video_.renderScanline(next_scanline_y_,bus_.videoRam(),bus_.objectRam());
    if(next_scanline_y_+1<KingBallTiming::VisibleYEnd){
        ++next_scanline_y_;
        next_scanline_+=KingBallTiming::MainCyclesPerScanline;
    }else{
        // Beam travels through lines 240..263 and 0..15 before the next visible row.
        const int blankLines=KingBallTiming::VerticalTotal-(KingBallTiming::VisibleYEnd-1)+KingBallTiming::VisibleYStart;
        next_scanline_y_=KingBallTiming::VisibleYStart;
        next_scanline_+=u64(blankLines)*KingBallTiming::MainCyclesPerScanline;
    }
}
void Emulator::processEvents(){
    if(machine_cycle_==next_scanline_)serviceVideoScanline();
    if(machine_cycle_==next_vblank_){
        // The 224 visible scanlines are now complete. Present them before the
        // VBLANK edge clocks the interrupt flip-flop, then clear the work raster
        // for the following frame.
        video_.presentFrame();++frame_counter_;video_.beginFrame();
        serviceVblank();
    }
}
void Emulator::onCpuTStates(int tstates){
    if(tstates<=0) return;
    const u64 target=machine_cycle_+u64(tstates);
    while(machine_cycle_<target){u64 boundary=target;if(next_vblank_>machine_cycle_&&next_vblank_<boundary)boundary=next_vblank_;if(next_scanline_>machine_cycle_&&next_scanline_<boundary)boundary=next_scanline_;advanceDevices(boundary-machine_cycle_);processEvents();}
}
int Emulator::stepInstruction(){if(!rom_loaded_)return 0;return cpu_.step();}
void Emulator::runFrame(){if(!rom_loaded_)return;u64 target=frame_counter_+1;while(frame_counter_<target)if(cpu_.step()<=0)break;}
void Emulator::runFrames(u64 n){while(n--)runFrame();}
}

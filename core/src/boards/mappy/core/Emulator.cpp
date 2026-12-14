// Created by Jacob Hodgkins
#include "Emulator.h"

namespace board_mappy {
namespace {
static const u64 CyclesPerLine=96;
static const u64 LinesPerFrame=264;
static const u64 CyclesPerFrame=CyclesPerLine*LinesPerFrame;
}

Emulator::Emulator():main_(false),sub_(true),loaded_(false),frames_(0),last_watchdog_(0),watchdog_age_(0),main_deadline_(0),sub_deadline_(0){
    main_.connect(&bus_);
    sub_.connect(&bus_);
    bus_.connect(&rom_,&audio_,&input_,&main_,&sub_);
}

bool Emulator::loadEmbeddedRomSet(std::string&error){
    if(!rom_.loadEmbedded(error))return false;
    loaded_=true;
    video_.configure(rom_.tiles(),rom_.sprites(),rom_.paletteProm(),rom_.charLookup(),rom_.spriteLookup());
    audio_.setWaveformPROM(rom_.waveformProm());
    reset();
    return true;
}

void Emulator::reset(){
    if(!loaded_)return;
    input_.reset();
    audio_.reset();
    audio_.setWaveformPROM(rom_.waveformProm());
    bus_.reset();
    main_.setResetLine(false);
    main_.reset();
    sub_.reset();
    sub_.setResetLine(true);
    frames_=0;
    last_watchdog_=0;
    watchdog_age_=0;
    main_deadline_=sub_deadline_=0;
    video_.reset();
}

void Emulator::runCpuTo(M6809&c,u64 target){
    while(c.totalCycles()<target){
        const int used=c.step();
        if(&c==&main_)audio_.tick(used);
    }
}

void Emulator::runFrame(){
    if(!loaded_)return;
    const u64 m0=main_deadline_,s0=sub_deadline_;
    for(unsigned line=0;line<LinesPerFrame;++line){
        const u64 mLine=m0+u64(line)*CyclesPerLine,sLine=s0+u64(line)*CyclesPerLine;
        if(line==224){
            video_.render(bus_.videoRam(),bus_.workRam(),bus_.scroll(),bus_.flip());
            if(bus_.mainIrqEnabled())main_.setIRQ(true);
            if(bus_.subIrqEnabled())sub_.setIRQ(true);
            // The 58XX devices execute about 50 us after vblank starts. At
            // 1.536 MHz that is 76.8 cycles, so 77 is the nearest whole cycle.
            runCpuTo(main_,mLine+77);
            runCpuTo(sub_,sLine+77);
            bus_.runCustomIO();
        }
        runCpuTo(main_,m0+u64(line+1)*CyclesPerLine);
        runCpuTo(sub_,s0+u64(line+1)*CyclesPerLine);
    }
    // Advance ideal hardware deadlines rather than instruction overshoot.
    main_deadline_=m0+CyclesPerFrame;
    sub_deadline_=s0+CyclesPerFrame;
    ++frames_;
    if(bus_.watchdogWrites()!=last_watchdog_){
        last_watchdog_=bus_.watchdogWrites();
        watchdog_age_=0;
    } else if(++watchdog_age_>=8){
        bus_.reset();
        main_.reset();
        sub_.reset();
        sub_.setResetLine(true);
        watchdog_age_=0;
        main_deadline_=sub_deadline_=0;
    }
}

EmulatorRuntimeStateSnapshot Emulator::captureRuntimeStateSnapshot() const {
    EmulatorRuntimeStateSnapshot s;
    s.rom_loaded=loaded_;
    s.main_cpu=main_.captureState();
    s.sub_cpu=sub_.captureState();
    s.bus=bus_.captureState();
    s.audio=audio_.captureCoreState();
    s.input=input_.captureState();
    s.frame_counter=frames_;
    s.last_watchdog_writes=last_watchdog_;
    s.watchdog_age_vblanks=watchdog_age_;
    s.main_deadline=main_deadline_;
    s.sub_deadline=sub_deadline_;
    return s;
}

bool Emulator::restoreRuntimeStateSnapshot(const EmulatorRuntimeStateSnapshot& s) {
    if(!loaded_ || !s.rom_loaded) return false;
    input_.restoreState(s.input);
    bus_.restoreState(s.bus);
    main_.restoreState(s.main_cpu);
    sub_.restoreState(s.sub_cpu);
    audio_.restoreCoreState(s.audio);
    frames_=s.frame_counter;
    last_watchdog_=s.last_watchdog_writes;
    watchdog_age_=s.watchdog_age_vblanks;
    main_deadline_=s.main_deadline;
    sub_deadline_=s.sub_deadline;
    return true;
}

EmulatorStateSnapshot Emulator::captureStateSnapshot() const {
    EmulatorStateSnapshot s;
    s.runtime=captureRuntimeStateSnapshot();
    s.video=video_.captureState();
    s.audio=audio_.captureState();
    return s;
}

bool Emulator::restoreStateSnapshot(const EmulatorStateSnapshot& s) {
    if(!restoreRuntimeStateSnapshot(s.runtime)) return false;
    audio_.restoreState(s.audio);
    if(!video_.restoreState(s.video)) return false;
    return true;
}

} // namespace board_mappy

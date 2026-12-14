#include "Emulator.h"
#include "../rom/EmbeddedDigDugROM.h"
#include <algorithm>
#include <limits>

namespace board_digdug {

Emulator::Emulator()
 : rom_loaded_(false),machine_cycle_(0),frame_counter_(0),next_vblank_(0),next_frame_(0),
   next_sound_nmi_(0),next_06_edge_(std::numeric_limits<u64>::max()),last_06_control_(0),
   io06_read_stretch_(false),last_watchdog_writes_(0),watchdog_age_frames_(0),watchdog_reset_count_(0) {
    video_.connectBus(&bus_);
    bus_.connect(&video_,&audio_,&input_,&cpus_[0],&cpus_[1],&cpus_[2]);
    for(int i=0;i<3;++i){cpus_[i].connectBus(&bus_.cpuBus(i));cpus_[i].connectTimingObserver(0);cpu_time_[i]=0;}
}

bool Emulator::installRomSet(const RomSet&r,std::string&error){
    if(!r.validateCanonicalDigDug(error))return false;
    if(!bus_.installProgramROMs(r.mainProgramROM(),r.subProgramROM(),r.soundProgramROM())){error="Dig Dug program ROM assembly failed.";return false;}
    video_.setCharacterROM(r.characterROM()); video_.setSpriteROM(r.spriteROM());
    video_.setBackgroundROM(r.backgroundROM()); video_.setBackgroundMapROM(r.backgroundMapROM());
    if(!r.paletteProm()||!r.spriteLookupProm()||!r.backgroundLookupProm()||!r.waveformProm()){error="Dig Dug PROM set is incomplete.";return false;}
    video_.setPalettePROM(r.paletteProm()->data); video_.setSpriteLookupPROM(r.spriteLookupProm()->data); video_.setBackgroundLookupPROM(r.backgroundLookupProm()->data);
    audio_.setWaveformPROM(r.waveformProm()->data);
    rom_set_=r; rom_loaded_=true; powerCycle(); error.clear(); return true;
}

bool Emulator::loadRomSet(const std::string&p,std::string&e){RomSet r;if(!r.load(p,e))return false;return installRomSet(r,e);}
bool Emulator::loadEmbeddedRomSet(std::string&e){RomSet r;if(!loadEmbeddedDigDugROM(r,e))return false;return installRomSet(r,e);}
void Emulator::reset(){resetMachine(false,false);} void Emulator::powerCycle(){resetMachine(true,false);}

EmulatorRuntimeStateSnapshot Emulator::captureRuntimeStateSnapshot() const {
    EmulatorRuntimeStateSnapshot s; s.rom_loaded=rom_loaded_;
    for(int i=0;i<3;++i){s.cpus[static_cast<std::size_t>(i)]=cpus_[i].captureState();s.cpu_time[static_cast<std::size_t>(i)]=cpu_time_[i];}
    s.bus=bus_.captureState(); s.audio=audio_.captureCoreState(); s.input=input_.captureState();
    s.machine_cycle=machine_cycle_; s.frame_counter=frame_counter_; s.next_vblank=next_vblank_; s.next_frame=next_frame_;
    s.next_sound_nmi=next_sound_nmi_; s.next_06_edge=next_06_edge_; s.last_06_control=last_06_control_;
    s.io06_read_stretch=io06_read_stretch_; s.last_watchdog_writes=last_watchdog_writes_;
    s.watchdog_age_frames=watchdog_age_frames_; s.watchdog_reset_count=watchdog_reset_count_; return s;
}

bool Emulator::restoreRuntimeStateSnapshot(const EmulatorRuntimeStateSnapshot& s) {
    if(!rom_loaded_ || !s.rom_loaded) return false;
    input_.restoreState(s.input); bus_.restoreState(s.bus);
    for(int i=0;i<3;++i) cpus_[i].restoreState(s.cpus[static_cast<std::size_t>(i)]);
    audio_.restoreCoreState(s.audio); machine_cycle_=s.machine_cycle; frame_counter_=s.frame_counter;
    for(int i=0;i<3;++i) cpu_time_[i]=s.cpu_time[static_cast<std::size_t>(i)];
    next_vblank_=s.next_vblank; next_frame_=s.next_frame; next_sound_nmi_=s.next_sound_nmi; next_06_edge_=s.next_06_edge;
    last_06_control_=s.last_06_control; io06_read_stretch_=s.io06_read_stretch; last_watchdog_writes_=s.last_watchdog_writes;
    watchdog_age_frames_=s.watchdog_age_frames; watchdog_reset_count_=s.watchdog_reset_count;
    video_.renderFrame(); return true;
}

EmulatorStateSnapshot Emulator::captureStateSnapshot() const {
    EmulatorStateSnapshot s; s.rom_loaded=rom_loaded_;
    for(int i=0;i<3;++i){s.cpus[static_cast<std::size_t>(i)]=cpus_[i].captureState();s.cpu_time[static_cast<std::size_t>(i)]=cpu_time_[i];}
    s.bus=bus_.captureState(); s.video=video_.captureState(); s.audio=audio_.captureState(); s.input=input_.captureState();
    s.machine_cycle=machine_cycle_; s.frame_counter=frame_counter_; s.next_vblank=next_vblank_; s.next_frame=next_frame_;
    s.next_sound_nmi=next_sound_nmi_; s.next_06_edge=next_06_edge_; s.last_06_control=last_06_control_;
    s.io06_read_stretch=io06_read_stretch_; s.last_watchdog_writes=last_watchdog_writes_;
    s.watchdog_age_frames=watchdog_age_frames_; s.watchdog_reset_count=watchdog_reset_count_; return s;
}

bool Emulator::restoreStateSnapshot(const EmulatorStateSnapshot& s) {
    if(!rom_loaded_ || !s.rom_loaded) return false;
    input_.restoreState(s.input); bus_.restoreState(s.bus);
    for(int i=0;i<3;++i) cpus_[i].restoreState(s.cpus[static_cast<std::size_t>(i)]);
    audio_.restoreState(s.audio); if(!video_.restoreState(s.video)) return false;
    machine_cycle_=s.machine_cycle; frame_counter_=s.frame_counter;
    for(int i=0;i<3;++i) cpu_time_[i]=s.cpu_time[static_cast<std::size_t>(i)];
    next_vblank_=s.next_vblank; next_frame_=s.next_frame; next_sound_nmi_=s.next_sound_nmi; next_06_edge_=s.next_06_edge;
    last_06_control_=s.last_06_control; io06_read_stretch_=s.io06_read_stretch; last_watchdog_writes_=s.last_watchdog_writes;
    watchdog_age_frames_=s.watchdog_age_frames; watchdog_reset_count_=s.watchdog_reset_count; return true;
}

void Emulator::resetMachine(bool cold,bool watchdog){
    for(int i=0;i<3;++i)cpus_[i].reset();
    bus_.reset(cold); video_.reset(); input_.releaseMomentaryInputs(); audio_.setEnabled(true);
    machine_cycle_=0; frame_counter_=0; for(int i=0;i<3;++i)cpu_time_[i]=0;
    next_vblank_=static_cast<u64>(DigDugTiming::VblankStartScanline)*DigDugTiming::CpuCyclesPerScanline;
    next_frame_=DigDugTiming::CpuCyclesPerFrame;
    next_sound_nmi_=static_cast<u64>(64)*DigDugTiming::CpuCyclesPerScanline;
    next_06_edge_=std::numeric_limits<u64>::max(); last_06_control_=0; io06_read_stretch_=false;
    last_watchdog_writes_=bus_.watchdogWrites();watchdog_age_frames_=0;
    if(watchdog)++watchdog_reset_count_;
    video_.renderFrame();
}

u64 Emulator::io06PeriodCycles() const {
    const u8 c=bus_.io06Control();
    const unsigned shifts=(c>>5)&7;
    if(shifts==0)return std::numeric_limits<u64>::max();
    // 06XX clock = 18.432MHz / 6 / 64 = 48 kHz. One asserted NMI per divided-clock cycle.
    return 64ULL*(1ULL<<shifts);
}

void Emulator::sync06Timer(){
    const u8 c=bus_.io06Control();
    if(c==last_06_control_)return;
    last_06_control_=c;
    if((c&0xe0)==0){next_06_edge_=std::numeric_limits<u64>::max();io06_read_stretch_=false;return;}
    io06_read_stretch_=(c&0x10)!=0;
    next_06_edge_=machine_cycle_+io06PeriodCycles();
}

void Emulator::runCpusTo(u64 t){
    for(int i=0;i<3;++i){
        const bool held=(i!=0)&&bus_.subordinateResetAsserted();
        if(held){cpu_time_[i]=t;continue;}
        while(cpu_time_[i]<t){int c=cpus_[i].step();if(c<=0)c=4;cpu_time_[i]+=static_cast<u64>(c);}
    }
}

void Emulator::serviceEvents(){
    sync06Timer();
    if(machine_cycle_==next_sound_nmi_){
        if(bus_.soundNmiEnabled()&&!bus_.subordinateResetAsserted())cpus_[2].requestNmi();
        const u64 frameBase=(machine_cycle_/DigDugTiming::CpuCyclesPerFrame)*DigDugTiming::CpuCyclesPerFrame;
        const u64 pos=machine_cycle_-frameBase;
        next_sound_nmi_=frameBase+((pos<static_cast<u64>(192)*DigDugTiming::CpuCyclesPerScanline)?192ULL:static_cast<u64>(DigDugTiming::VerticalTotal+64))*DigDugTiming::CpuCyclesPerScanline;
    }
    if(machine_cycle_==next_06_edge_){
        // Reads suppress the first NMI so the MCU has a clock to present data.
        if(io06_read_stretch_) io06_read_stretch_=false; else bus_.io06NmiPulse();
        const u64 p=io06PeriodCycles();next_06_edge_=(p==std::numeric_limits<u64>::max())?p:machine_cycle_+p;
    }
    if(machine_cycle_==next_vblank_){
        if(bus_.mainIrqEnabled())cpus_[0].requestIrq(0xff);
        if(bus_.subIrqEnabled()&&!bus_.subordinateResetAsserted())cpus_[1].requestIrq(0xff);
        video_.renderFrame();
        next_vblank_+=DigDugTiming::CpuCyclesPerFrame;
    }
    if(machine_cycle_==next_frame_){
        ++frame_counter_;
        next_frame_+=DigDugTiming::CpuCyclesPerFrame;
        if(bus_.watchdogWrites()!=last_watchdog_writes_){last_watchdog_writes_=bus_.watchdogWrites();watchdog_age_frames_=0;}
        else if(++watchdog_age_frames_>=16){resetMachine(false,true);}
    }
}

void Emulator::runTo(u64 target){
    while(machine_cycle_<target){
        sync06Timer();
        u64 next=target;
        next=std::min(next,next_vblank_);next=std::min(next,next_frame_);next=std::min(next,next_sound_nmi_);next=std::min(next,next_06_edge_);
        // Keep CPU/custom-I/O synchronization bounded even when no raster event is nearby.
        next=std::min(next,machine_cycle_+64);
        if(next<=machine_cycle_)next=machine_cycle_+1;
        runCpusTo(next);
        const int delta=static_cast<int>(next-machine_cycle_);audio_.tick(delta);machine_cycle_=next;
        serviceEvents();
        // A watchdog reset rewinds the board timeline. The caller requested one frame;
        // continue from the new epoch rather than comparing against the stale target.
        if(machine_cycle_==0 && target>DigDugTiming::CpuCyclesPerFrame) target=DigDugTiming::CpuCyclesPerFrame;
    }
}

void Emulator::runFrame(){const u64 start=frame_counter_;while(frame_counter_==start)runTo(next_frame_);}
void Emulator::runFrames(u64 n){while(n--)runFrame();}

} // namespace board_digdug

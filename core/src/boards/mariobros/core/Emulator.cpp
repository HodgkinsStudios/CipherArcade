#include "Emulator.h"
#include <algorithm>
namespace board_mariobros {
Emulator::Emulator():rom_loaded_(false),machine_cycle_(0),frame_counter_(0),next_scanline_(MarioTiming::CpuCyclesPerScanline*MarioTiming::VisibleYStart),next_vblank_(MarioTiming::VblankStartCpuCycle),next_frame_(MarioTiming::CpuCyclesPerFrame){cpu_.connectBus(&bus_);cpu_.connectTimingObserver(this);bus_.connect(&video_,&audio_,&input_,&dma_,&cpu_);}
bool Emulator::loadEmbeddedRomSet(std::string&error){RomSet r;if(!loadEmbeddedMarioROM(r,error))return false;if(!r.validateMarioF(error))return false;const std::vector<u8>prg=r.assembledProgramROM(),chr=r.assembledCharROM(),spr=r.assembledSpriteROM();const RomFile*p=r.palettePROM(),*snd=r.soundROM();if(prg.empty()||chr.empty()||spr.empty()||!p||!snd){error="Mario Bros ROM assembly failed";return false;}if(!bus_.installProgramROM(prg)||!video_.installROMs(chr,spr,p->data)){error="Could not install Mario Bros ROM regions";return false;}audio_.setSoundROM(snd->data);rom_set_=r;rom_loaded_=true;powerCycle();error.clear();return true;}
void Emulator::powerCycle(){bus_.powerOnReset();input_.reset();audio_.reset();cpu_.reset();machine_cycle_=0;frame_counter_=0;next_scanline_=MarioTiming::CpuCyclesPerScanline*MarioTiming::VisibleYStart;next_vblank_=MarioTiming::VblankStartCpuCycle;next_frame_=MarioTiming::CpuCyclesPerFrame;video_.render(bus_.videoRAM(),bus_.spriteRAM());}
void Emulator::reset(){bus_.reset();input_.releaseMomentaryInputs();audio_.reset();cpu_.reset();}
void Emulator::vblankEvent(){if(bus_.nmiMask())cpu_.requestNmi();next_vblank_+=MarioTiming::CpuCyclesPerFrame;}
void Emulator::scanlineEvent(){
    const int rawY=static_cast<int>((next_scanline_/MarioTiming::CpuCyclesPerScanline)%MarioTiming::VerticalTotal);
    if(rawY>=MarioTiming::VisibleYStart && rawY<MarioTiming::VisibleYEnd)
        video_.renderScanline(rawY,bus_.videoRAM(),bus_.spriteRAM());
    next_scanline_+=MarioTiming::CpuCyclesPerScanline;
}
void Emulator::frameEvent(){++frame_counter_;next_frame_+=MarioTiming::CpuCyclesPerFrame;}
void Emulator::advanceBoard(int cycles){int left=cycles;while(left>0){u64 event=std::min(next_scanline_,std::min(next_vblank_,next_frame_));u64 toEvent=event>machine_cycle_?event-machine_cycle_:0;if(toEvent==0){if(machine_cycle_==next_scanline_)scanlineEvent();if(machine_cycle_==next_vblank_)vblankEvent();if(machine_cycle_==next_frame_)frameEvent();continue;}const int step=static_cast<int>(std::min<u64>(static_cast<u64>(left),toEvent));audio_.tick(step);machine_cycle_+=step;left-=step;if(machine_cycle_==next_scanline_)scanlineEvent();if(machine_cycle_==next_vblank_)vblankEvent();if(machine_cycle_==next_frame_)frameEvent();}}
int Emulator::serviceDmaBus(){
    int total=0;
    while(dma_.busRequest()){
        const int t=dma_.stepByte(bus_);
        if(t<=0) break;
        advanceBoard(t);
        total+=t;
    }
    return total;
}
void Emulator::afterCpuBusWrite(){
    // BUSREQ can become asserted as a direct consequence of the just-completed
    // write. Service the full DMA burst before the Z80 starts its next M-cycle.
    if(dma_.busRequest()) serviceDmaBus();
}
void Emulator::onCpuTStates(int t){advanceBoard(t);}
int Emulator::stepInstruction(){
    if(!rom_loaded_)return 0;
    if(dma_.busRequest()) return serviceDmaBus();
    return cpu_.step();
}
void Emulator::runFrame(){if(!rom_loaded_)return;const u64 target=frame_counter_+1;while(frame_counter_<target)stepInstruction();}
void Emulator::runFrames(u64 n){for(u64 i=0;i<n;++i)runFrame();}
}

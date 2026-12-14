// Created by Jacob Hodgkins
#include "Emulator.h"
namespace board_donkeykong3 {
namespace { const u64 HblankCaptureOffsetMainCycles=167ULL; }
Emulator::Emulator():rom_loaded_(false),machine_cycle_(0),frame_counter_(0),
 next_vblank_cycle_(DonkeyKongTiming::VblankStartCpuCycle),next_frame_cycle_(DonkeyKongTiming::CpuCyclesPerFrame),
 next_scanline_capture_cycle_(HblankCaptureOffsetMainCycles),next_scanline_index_(0),main_nmi_line_asserted_(false){
 cpu_.connectBus(&bus_);cpu_.connectTimingObserver(this);bus_.connect(&rom_,&input_,&audio_);
}
bool Emulator::loadEmbeddedRomSet(std::string& e){if(!loadEmbeddedDonkeyKong3RomSet(rom_,e))return false;rom_loaded_=true;video_.installRom(&rom_);audio_.installRom(&rom_);powerCycle();return true;}
void Emulator::powerCycle(){
 cpu_.reset();bus_.reset();input_.reset();audio_.powerOnReset();video_.reset();
 machine_cycle_=frame_counter_=0;next_vblank_cycle_=DonkeyKongTiming::VblankStartCpuCycle;next_frame_cycle_=DonkeyKongTiming::CpuCyclesPerFrame;
 next_scanline_capture_cycle_=HblankCaptureOffsetMainCycles;next_scanline_index_=0;main_nmi_line_asserted_=false;
}
void Emulator::reset(){powerCycle();}
int Emulator::stepInstruction(){if(!rom_loaded_)return 0;return cpu_.step();}
void Emulator::runFrame(){const u64 n=frame_counter_+1;while(rom_loaded_&&frame_counter_<n)stepInstruction();}
void Emulator::runFrames(u64 n){while(n--)runFrame();}
void Emulator::captureScanline(int raw){video_.renderScanline(raw,bus_.videoRam(),bus_.spriteRam(),bus_.paletteBank(),bus_.spriteBank(),bus_.gfxBank(),bus_.flipScreen());}
void Emulator::advanceMachineTime(int clocks){
 if(clocks<=0) return;
 const u64 target=machine_cycle_+u64(clocks);
 while(machine_cycle_<target){
   if(!bus_.nmiEnabled())main_nmi_line_asserted_=false;
   u64 next=target;
   if(next_scanline_capture_cycle_>=machine_cycle_&&next_scanline_capture_cycle_<next)next=next_scanline_capture_cycle_;
   if(next_vblank_cycle_>=machine_cycle_&&next_vblank_cycle_<next)next=next_vblank_cycle_;
   if(next_frame_cycle_>=machine_cycle_&&next_frame_cycle_<next)next=next_frame_cycle_;
   if(next>machine_cycle_){
     const u64 delta=next-machine_cycle_;
     audio_.advanceMainCpuClocks(static_cast<int>(delta));
     machine_cycle_=next;
   }
   bool event=false;
   if(machine_cycle_==next_scanline_capture_cycle_){
     captureScanline(next_scanline_index_);
     next_scanline_index_=(next_scanline_index_+1)%DonkeyKongTiming::VerticalTotal;
     next_scanline_capture_cycle_+=DonkeyKongTiming::CpuCyclesPerScanline;
     event=true;
   }
   if(machine_cycle_==next_vblank_cycle_){
     if(bus_.nmiEnabled()&&!main_nmi_line_asserted_){cpu_.requestNmi();main_nmi_line_asserted_=true;}
     // Both DK3 RP2A03 NMI pins are tied directly to VBLANK.  Deliver the edge
     // at the exact board-time boundary instead of at the end of the surrounding
     // Z80 M-cycle.
     audio_.requestVblankNmi();
     next_vblank_cycle_+=DonkeyKongTiming::CpuCyclesPerFrame;
     event=true;
   }
   if(machine_cycle_==next_frame_cycle_){++frame_counter_;next_frame_cycle_+=DonkeyKongTiming::CpuCyclesPerFrame;event=true;}
   if(!event&&machine_cycle_==target)break;
 }
}
void Emulator::onCpuTStates(int t){bus_.clockDmaWhileCpuRuns(t);advanceMachineTime(t);}
int Emulator::consumeCpuHold(){
 if(!bus_.dmaHoldRequested()) return 0;
 bus_.setDmaBusAcknowledge(true);
 int held=0;
 const int Guard=262144;
 while(bus_.dmaHoldRequested()&&held<Guard){bus_.clockDmaHeldMainCpuCycle();advanceMachineTime(1);++held;}
 bus_.setDmaBusAcknowledge(false);return held;
}
}

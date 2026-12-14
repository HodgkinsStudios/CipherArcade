#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedBubbleBobbleROM.h"
#include <vector>
namespace board_bubblebobble {
Emulator::Emulator():main_bus_(Bus::Main),sub_bus_(Bus::Sub),sound_bus_(Bus::Sound),rom_loaded_(false),frame_counter_(0),main_cycle_debt_(0),sub_cycle_debt_(0),sound_cycle_debt_(0),mcu_cycle_debt_(0){
 sub_bus_.attachRoot(&main_bus_);sound_bus_.attachRoot(&main_bus_);
 main_bus_.connect(&video_,&audio_,&input_,&main_cpu_,&sub_cpu_,&sound_cpu_);
 main_bus_.connectMcu(&mcu_);mcu_.connectBoard(&main_bus_);
 sub_bus_.connect(&video_,&audio_,&input_,&main_cpu_,&sub_cpu_,&sound_cpu_);
 sound_bus_.connect(&video_,&audio_,&input_,&main_cpu_,&sub_cpu_,&sound_cpu_);
 main_cpu_.connectBus(&main_bus_);sub_cpu_.connectBus(&sub_bus_);sound_cpu_.connectBus(&sound_bus_);sound_cpu_.connectTimingObserver(&audio_);audio_.connectIrqCpu(&sound_cpu_);
}
bool Emulator::installRomSet(const RomSet& r,std::string& error){
 if(!r.validateCanonicalBubbleBobble(error))return false;
 std::vector<u8> mr=r.assembledProgramROM(),gfx=r.assembledGraphicsROM();const RomFile* sr=r.subCpuROM();const RomFile* ar=r.soundCpuROM();const RomFile* pr=r.videoProm();const RomFile* mc=r.mcuROM();
 if(mr.size()!=0x30000||gfx.size()!=0x80000||!sr||!ar||!pr||!mc){error="Could not assemble Bubble Bobble board regions.";return false;}
 if(!main_bus_.installROMs(mr,sr->data,ar->data)){error="Bubble Bobble CPU ROM region install failed.";return false;}
 if(!mcu_.installROM(mc->data)){error="Bubble Bobble MC6801U4 ROM install failed.";return false;}
 video_.setGraphicsROM(gfx);video_.setVideoPROM(pr->data);rom_set_=r;rom_loaded_=true;coldReset();error.clear();return true;
}
bool Emulator::loadEmbeddedRomSet(std::string& error){RomSet r;if(!loadEmbeddedBubbleBobbleROM(r,error))return false;return installRomSet(r,error);}
bool Emulator::loadRomSet(const std::string& path,std::string& error){RomSet r;if(!r.load(path,error))return false;return installRomSet(r,error);}
void Emulator::coldReset(){
 main_cpu_.reset();sub_cpu_.reset();sound_cpu_.reset();mcu_.reset();
 main_bus_.powerOnReset();video_.reset();audio_.reset();input_.releaseMomentaryInputs();
 frame_counter_=0;main_cycle_debt_=sub_cycle_debt_=sound_cycle_debt_=mcu_cycle_debt_=0;
}
void Emulator::reset(){
 // Board reset/watchdog reset is not a power cycle: external SRAM/video/palette/
 // shared RAM retain their contents. Bus::reset() clears the resettable latches
 // and asserts /SEQRES, which resets MCU internals without erasing its RAM.
 main_cpu_.reset();sub_cpu_.reset();sound_cpu_.reset();
 main_bus_.reset();video_.reset();audio_.reset();input_.releaseMomentaryInputs();
 frame_counter_=0;main_cycle_debt_=sub_cycle_debt_=sound_cycle_debt_=mcu_cycle_debt_=0;
}
void Emulator::runBudgetWithDebt(Z80& c,int budget,int& debt){
    if(budget<=0)return;
    if(debt>=budget){debt-=budget;return;}
    const int need=budget-debt;
    int used=0;
    while(used<need){const int n=c.step();if(n<=0)break;used+=n;}
    debt=(used>=need)?(used-need):0;
}

void Emulator::runMcuBudgetWithDebt(M6801U4& c,int budget,int& debt){
    if(budget<=0)return;
    if(debt>=budget){debt-=budget;return;}
    const int need=budget-debt;int used=0;
    while(used<need){const int n=c.step();if(n<=0)break;used+=n;}
    debt=(used>=need)?(used-need):0;
}
void Emulator::runFrame(){
 if(!rom_loaded_)return;
 // SCREEN(...).set_raw(..., 264, 16, 240) means VBLANK wraps over the
 // frame boundary: it is high for vpos 240..263 *and* 0..15, then falls at
 // vpos 16. Keep the MCU IRQ1 level faithful across runFrame() boundaries.
 // The visible bitmap is captured immediately before VBLANK rises at vpos 240,
 // so writes made during blanking naturally affect the following displayed frame.
 mcu_.setIrq1(true);
 for(int line=0;line<BubbleTiming::VerticalTotal;++line){
   if(line==BubbleTiming::VBlankEndLine)
     mcu_.setIrq1(false);

   if(line==BubbleTiming::VBlankStartLine){
     // MAME's default screen update occurs before the VBLANK callback.
     video_.render(main_bus_.videoRam(),main_bus_.objectRam(),main_bus_.paletteRam());
     mcu_.setIrq1(true);
     if(main_bus_.subReleased())sub_cpu_.requestIrqHold(0xff);
     if(main_bus_.watchdogVblank()){
       reset();
       return;
     }
   }

   if(main_bus_.mcuEnabled())runMcuBudgetWithDebt(mcu_,int(BubbleTiming::McuCyclesPerScanline),mcu_cycle_debt_);
   else mcu_cycle_debt_=0;

   runBudgetWithDebt(main_cpu_,int(BubbleTiming::CpuCyclesPerScanline),main_cycle_debt_);
   if(main_bus_.subReleased())runBudgetWithDebt(sub_cpu_,int(BubbleTiming::CpuCyclesPerScanline),sub_cycle_debt_);
   else sub_cycle_debt_=0;

   if(main_bus_.soundReleased())
     runBudgetWithDebt(sound_cpu_,int(BubbleTiming::SoundCyclesPerScanline),sound_cycle_debt_);
   else{
     // The Yamaha clocks continue while the sound Z80 is held in reset.
     sound_cycle_debt_=0;
     audio_.tickSoundCycles(int(BubbleTiming::SoundCyclesPerScanline));
   }

 }
 ++frame_counter_;
}
}

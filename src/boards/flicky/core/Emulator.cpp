#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedFlickyROM.h"
namespace board_flicky {
Emulator::Emulator():rom_loaded_(false),machine_cycle_(0),frame_counter_(0),next_vblank_(FlickyTiming::VblankStartCycle),next_frame_(FlickyTiming::CpuCyclesPerFrame),next_sound_irq_(32*FlickyTiming::CpuCyclesPerScanline){
    main_cpu_.connectBus(&bus_);main_cpu_.connectTimingObserver(this);sound_cpu_.connectBus(&sound_bus_);
    bus_.connect(&video_,&audio_,&input_,&sound_cpu_);sound_bus_.connect(&bus_,&audio_,&sound_cpu_);
}
bool Emulator::install(const RomSet&r,std::string&error){if(!r.complete()){error="Incomplete Flicky ROM set.";return false;}rom_=r;if(!bus_.installProgramROM(rom_.mainEncrypted())||!sound_bus_.installROM(rom_.sound())){error="Internal ROM install failure.";return false;}video_.setTileROM(rom_.tiles());video_.setSpriteROM(rom_.sprites());video_.setLookupPROM(rom_.lookup());rom_loaded_=true;resetMachine(true);error.clear();return true;}
bool Emulator::loadEmbeddedRomSet(std::string&error){RomSet r;if(!loadEmbeddedFlickyROM(r,error))return false;return install(r,error);}
void Emulator::resetMachine(bool cold){if(cold){bus_.powerOnReset();input_.reset();}else{bus_.reset();input_.releaseMomentaryInputs();}sound_bus_.reset();main_cpu_.reset();sound_cpu_.reset();video_.reset();audio_.reset();machine_cycle_=0;frame_counter_=0;next_vblank_=FlickyTiming::VblankStartCycle;next_frame_=FlickyTiming::CpuCyclesPerFrame;next_sound_irq_=32*FlickyTiming::CpuCyclesPerScanline;bus_.setMachineCycle(0);bus_.renderVideo();video_.beginFrame();}
void Emulator::reset(){if(rom_loaded_)resetMachine(false);}
void Emulator::dispatchUntil(u64 target){
    while(machine_cycle_<target){
        u64 stop=target;
        if(next_sound_irq_<stop)stop=next_sound_irq_;
        if(next_vblank_<stop)stop=next_vblank_;
        if(next_frame_<stop)stop=next_frame_;
        const u64 delta=stop-machine_cycle_;
        if(delta){
            machine_cycle_=stop;
            bus_.setMachineCycle(machine_cycle_);
            // Keep the sound CPU near the same physical 4 MHz timestamp before
            // delivering board timer edges. PSG writes timestamp themselves, so
            // PCM is generated using the register state that existed at that time.
            syncSound();
            audio_.advanceToBoardCycle(machine_cycle_);
        }
        bool event=false;
        if(machine_cycle_==next_sound_irq_){sound_cpu_.requestIrqHold(0xff);next_sound_irq_+=64*FlickyTiming::CpuCyclesPerScanline;event=true;}
        if(machine_cycle_==next_vblank_){bus_.renderVideo();main_cpu_.requestIrqHold(0xff);next_vblank_+=FlickyTiming::CpuCyclesPerFrame;event=true;}
        if(machine_cycle_==next_frame_){++frame_counter_;video_.beginFrame();next_frame_+=FlickyTiming::CpuCyclesPerFrame;event=true;}
        if(!event&&delta==0)break;
    }
}
void Emulator::onCpuTStates(int t){if(t>0)dispatchUntil(machine_cycle_+u64(t));}
void Emulator::syncSound(){
    u64 guard=0;
    while(sound_cpu_.totalCycles()<machine_cycle_&&guard++<100000){
        const u64 ready=sound_bus_.readyUntil();
        if(ready>sound_cpu_.totalCycles()){
            // READY from either SN76489A drives the sound Z80 WAIT input. Do
            // not execute a future bus cycle before real board time reaches
            // the READY edge; once it has, account for the elapsed WAIT time.
            if(machine_cycle_<ready) break;
            sound_cpu_.consumeExternalWait(int(ready-sound_cpu_.totalCycles()));
            continue;
        }
        int c=sound_cpu_.step();if(c<=0)break;
    }
}
int Emulator::stepInstruction(){if(!rom_loaded_)return 0;u64 before=machine_cycle_;int c=main_cpu_.step();syncSound();return c>0?int(machine_cycle_-before):c;}
void Emulator::runFrame(){if(!rom_loaded_)return;u64 target=frame_counter_+1;while(frame_counter_<target){if(stepInstruction()<=0)break;}}
}

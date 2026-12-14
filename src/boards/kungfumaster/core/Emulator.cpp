#include "Emulator.h"
#include "Timing.h"
#include "../rom/EmbeddedKungFuROM.h"
namespace board_kungfumaster {
Emulator::Emulator():rom_loaded_(false),machine_cycle_(0),frame_counter_(0),cycle_in_frame_(0),vblank_irq_fired_(false){cpu_.connectBus(&bus_);cpu_.connectTimingObserver(this);bus_.connect(&video_,&audio_,&input_,&cpu_);}
bool Emulator::loadEmbeddedRomSet(std::string& e){RomSet r;if(!loadEmbeddedKungFuROM(r,e))return false;if(!r.validateKungFuMaster(e))return false;if(!bus_.installProgramROM(r.mainProgram())){e="Could not install M62 main program ROM";return false;}rom_set_=r;video_.setTileROM(r.tileGraphics());video_.setSpriteROM(r.spriteGraphics());auto hp=r.spriteHeightProm();if(hp)video_.setSpriteHeightPROM(hp->data);video_.setTileColorPROM(r.tileColorProms());video_.setSpriteColorPROM(r.spriteColorProms());audio_.setSoundROM(r.soundRegion());rom_loaded_=true;reset();e.clear();return true;}
void Emulator::reset(){cpu_.reset();bus_.powerOnReset();video_.reset();audio_.reset();input_.reset();machine_cycle_=frame_counter_=cycle_in_frame_=0;vblank_irq_fired_=false;if(rom_loaded_)video_.renderFrame(bus_.tileRam(),bus_.spriteRam(),bus_.hscroll());}
int Emulator::stepInstruction(){return rom_loaded_?cpu_.step():0;}
void Emulator::onCpuTStates(int t){
    if(t<=0)return;
    audio_.tick(t);
    machine_cycle_+=static_cast<u64>(t);
    cycle_in_frame_+=static_cast<u64>(t);

    // A Z80 instruction is far shorter than one frame.  Test only the timing
    // boundaries it can actually cross instead of iterating once per T-state.
    if(!vblank_irq_fired_&&cycle_in_frame_>=M62Timing::VblankStartCpuCycle){
        cpu_.requestIrq(0xff);
        vblank_irq_fired_=true;
    }
    if(cycle_in_frame_>=M62Timing::CpuCyclesPerFrame){
        cycle_in_frame_-=M62Timing::CpuCyclesPerFrame;
        ++frame_counter_;
        vblank_irq_fired_=false;
    }
}
void Emulator::runFrame(){
    if(!rom_loaded_)return;
    input_.beginFrame();
    const u64 target=frame_counter_+1;
    while(frame_counter_<target)cpu_.step();
    video_.renderFrame(bus_.tileRam(),bus_.spriteRam(),bus_.hscroll());
    input_.endFrame();
}
void Emulator::runFrames(u64 n){while(n--)runFrame();}
}

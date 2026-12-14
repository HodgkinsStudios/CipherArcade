// Created by Jacob Hodgkins
#include "Emulator.h"
#include "../rom/EmbeddedElevatorActionROM.h"
namespace board_elevatoraction {
static const u64 kFrameCycles=67584;
static const u64 kVblankCycle=61440;
static const u64 kSoundIrqCycles=81920;
Emulator::Emulator():rom_loaded_(false){main_cpu_.connectBus(&main_bus_);main_cpu_.connectTimingObserver(this);sound_cpu_.connectBus(&sound_bus_);sound_clock_observer_.setOwner(this);sound_cpu_.connectTimingObserver(&sound_clock_observer_);audio_.setDipReaders([this](){return input_.dsw2();},[this](){return input_.dsw3();});audio_.setNmiCallback([this](){sound_cpu_.requestNmi();});}
bool Emulator::loadEmbeddedRomSet(std::string& e){if(!loadEmbeddedElevatorActionROM(rom_set_,e))return false;if(!rom_set_.validateElevatorAction(e))return false;std::vector<u8> main=rom_set_.assembledMainROM(),snd=rom_set_.assembledAudioROM(),gfx=rom_set_.assembledGraphicsROM(),mcurom=rom_set_.mcuROM();video_.setPriorityPROM(rom_set_.priorityPROM());main_bus_.configure(main,gfx,&input_,&video_,&audio_,&mcu_);sound_bus_.configure(snd,&audio_);mcu_.configure(mcurom,[this](u16 a){return main_bus_.read8(a);},[this](u16 a,u8 v){main_bus_.write8(a,v);},[](){});rom_loaded_=true;reset();return true;}
void Emulator::reset(){if(!rom_loaded_)return;input_.reset();video_.reset();video_.setPriorityPROM(rom_set_.priorityPROM());audio_.reset();main_bus_.reset();sound_bus_.reset();main_cpu_.reset();sound_cpu_.reset();mcu_.reset();machine_cycle_=frame_counter_=0;next_vblank_=kVblankCycle;next_frame_=kFrameCycles;next_sound_irq_=kSoundIrqCycles;last_watchdog_=main_bus_.watchdogWrites();watchdog_age_=0;watchdog_reset_pending_=false;}
void Emulator::softResetFromWatchdog(){
    // The 74LS393 watchdog schedules a machine soft reset in the reference
    // implementation.  Do not power-clear shared RAM and do not rewind the
    // global scheduler epoch: both secondary CPUs are targeted from absolute
    // board time, so preserving their cycle counters also prevents a massive
    // artificial catch-up burst after reset.
    audio_.softResetDevices();
    main_bus_.machineSoftReset();
    main_cpu_.softReset();
    sound_cpu_.softReset();
    mcu_.softReset();
    last_watchdog_=main_bus_.watchdogWrites();
    watchdog_age_=0;
    watchdog_reset_pending_=false;
}

void Emulator::syncWatchdogKick(){
    // D50D asynchronously clears/reloads the external watchdog divider. Track
    // the write as soon as the completed board transaction is visible rather
    // than waiting until the next vblank. The next vblank then consumes the
    // first of the freshly loaded 128 counts, exactly like the 74LS393 path.
    if(main_bus_.watchdogWrites()!=last_watchdog_){
        last_watchdog_=main_bus_.watchdogWrites();
        watchdog_age_=0;
    }
}

void Emulator::renderVblank(){
    video_.renderFrame(main_bus_.charRam(),main_bus_.vram(0),main_bus_.vram(1),main_bus_.vram(2),main_bus_.colScroll(),main_bus_.spriteRam(),main_bus_.paletteRam(),main_bus_.scroll(),main_bus_.colorbank(),main_bus_.videoMode(),main_bus_.videoPriority(),main_bus_.charGeneration(),main_bus_.vramGeneration(),main_bus_.paletteGeneration());
    main_cpu_.requestIrq(0xff);
    syncWatchdogKick();
    if(++watchdog_age_>=128){
        // MAME's watchdog device schedules a soft machine reset rather than
        // resetting devices from inside the vblank callback. Our Z80 core is
        // instruction-granular, so defer the device reset to the synchronized
        // end of stepInstruction() and never mutate registers mid-instruction.
        watchdog_reset_pending_=true;
        watchdog_age_=128;
    }
}

void Emulator::servicePendingReset(){
    if(watchdog_reset_pending_)softResetFromWatchdog();
}
void Emulator::dispatchEvents(){while(machine_cycle_>=next_vblank_){renderVblank();next_vblank_+=kFrameCycles;}while(machine_cycle_>=next_frame_){++frame_counter_;next_frame_+=kFrameCycles;}}
void Emulator::SoundClockObserver::onCpuTStates(int t){if(owner_)owner_->onSoundCpuTStates(t);}
void Emulator::onSoundCpuTStates(int t){
    if(t<=0)return;
    // The PSGs share the audio-board oscillator domain. Drive their native
    // stream from the 3 MHz sound CPU clock (one AY source sample per 16 Z80
    // T-states) so register writes take effect at the correct sound-CPU edge.
    audio_.tickSoundCycles(t);
    while(sound_cpu_.totalCycles()>=next_sound_irq_){
        sound_cpu_.requestIrq(0xff);
        next_sound_irq_+=kSoundIrqCycles;
    }
}
void Emulator::advanceBoard(int c){
    if(c<=0)return;
    machine_cycle_+=static_cast<u64>(c);
    // Catch both secondary processors up before dispatching board-time events.
    // A main Z80 read/write happens after its M-cycle observer returns, so this
    // places sound/MCU activity that occurred earlier in the interval before
    // the main bus strobe and before a crossed vblank edge.
    runSecondaryProcessors();
    dispatchEvents();
}
void Emulator::onCpuTStates(int t){advanceBoard(t);}
void Emulator::runSecondaryProcessors(){
    const u64 starget=(machine_cycle_*3)/4;
    while(sound_cpu_.totalCycles()<starget)sound_cpu_.step();
    const u64 mtarget=(machine_cycle_*3)/16;
    while(mcu_.totalCycles()<mtarget)mcu_.step();
}
int Emulator::stepInstruction(){
    if(!rom_loaded_)return 0;
    int c;
    if(mcu_.busRequest()){
        // BUSACK is asserted only after the Z80 yields the bus at an instruction
        // boundary.  The MCU bridge uses this acknowledge, not BUSRQ itself,
        // when gating direct-read data onto its shared bus.
        mcu_.setBusAck(true);
        c=4;
        advanceBoard(c);
    }else{
        mcu_.setBusAck(false);
        c=main_cpu_.step();
    }
    runSecondaryProcessors();
    // D50D can be reached by either the main CPU or the MCU's direct bus
    // master path. Synchronize after both have run so a watchdog kick takes
    // effect before the following vblank.
    syncWatchdogKick();
    // If the MCU released BUSRQ while it was running, the acknowledge falls
    // before the next main-CPU bus transaction.
    if(!mcu_.busRequest())mcu_.setBusAck(false);
    servicePendingReset();
    return c;
}
void Emulator::runFrame(){u64 target=frame_counter_+1;while(frame_counter_<target)stepInstruction();}
}

#include "Emulator.h"
#include "Timing.h"
#include <algorithm>
namespace invemu {
Emulator::Emulator():cpu_(*this),rom_loaded_(false),machine_cycle_(0),frame_counter_(0),next_interrupt_cycle_(0),interrupt_phase_(0),watchdog_deadline_cycle_(0),watchdog_resets_(0),shift_data_(0),shift_amount_(0),sound3_(0),sound5_(0),flip_screen_(false){ memory_.fill(0); }
bool Emulator::loadVerifiedMemory(const std::array<u8,0x6000>& data,std::string& error){memory_=data;error.clear();rom_loaded_=true;resetMachine();return true;}
void Emulator::resetMachine(){
    if(!rom_loaded_)return;
    // Only physical RAM is cleared for our explicit user reset.  The upper ROM
    // decode window remains intact (unpopulated bytes are zero-filled by the
    // embedded ROM image loader).
    std::fill(memory_.begin()+0x2000,memory_.begin()+0x4000,0);
    cpu_.reset();video_.reset();audio_.reset();input_.releaseMomentaryInputs();
    machine_cycle_=0;frame_counter_=0;next_interrupt_cycle_=SpaceInvadersTiming::FirstRst1Cycle;interrupt_phase_=0;
    watchdog_deadline_cycle_=SpaceInvadersTiming::WatchdogTimeoutCycles;watchdog_resets_=0;
    shift_data_=0;shift_amount_=sound3_=sound5_=0;flip_screen_=false;
}
void Emulator::watchdogReset(){
    // A watchdog pulse resets the machine logic but does not magically erase
    // dynamic RAM.  Keep the free-running raster/cycle timeline intact so the
    // interrupt phase remains tied to the video counters.
    cpu_.reset();audio_.reset();input_.releaseMomentaryInputs();
    shift_data_=0;shift_amount_=sound3_=sound5_=0;flip_screen_=false;
    watchdog_deadline_cycle_=machine_cycle_+SpaceInvadersTiming::WatchdogTimeoutCycles;
    ++watchdog_resets_;
}
void Emulator::reset(){ resetMachine(); }
u8 Emulator::readMemory(u16 a){
    a&=0x7fff;
    if(a>=0x6000) a=u16(a-0x4000); // RAM mirror: 6000-7fff -> 2000-3fff
    return memory_[a];              // 0000-1fff ROM, 2000-3fff RAM, 4000-5fff ROM window
}
void Emulator::writeMemory(u16 a,u8 v){
    a&=0x7fff;
    if(a>=0x6000) a=u16(a-0x4000);
    if(a>=0x2000 && a<0x4000) memory_[a]=v;
}
u8 Emulator::readPort(u8 p){
    // PCB #739 read decoder mirrors the four readable sources at +4, while
    // writes to ports 4-6 retain their independent shifter/sound/watchdog roles.
    switch(p&3){
        case 0:return input_.readPort0();
        case 1:return input_.readPort1();
        case 2:return input_.readPort2();
        default:return u8((shift_data_>>(8-(shift_amount_&7)))&0xff);
    }
}
void Emulator::writePort(u8 p,u8 v){ switch(p&7){case 2:shift_amount_=v&7;break;case 3:sound3_=v;audio_.writePort3(v);break;case 4:shift_data_=u16((u16(v)<<8)|(shift_data_>>8));break;case 5:sound5_=v;audio_.writePort5(v);flip_screen_=input_.state().cocktail&&((v&0x20)!=0);break;case 6:watchdog_deadline_cycle_=machine_cycle_+SpaceInvadersTiming::WatchdogTimeoutCycles;break;default:break;} }
void Emulator::serviceTimedEvents(){
    while(machine_cycle_>=next_interrupt_cycle_){
        if(interrupt_phase_==0){
            // The first interrupt is generated at displayed scanline 96 and supplies RST 1.
            cpu_.requestInterrupt(0xcf);
            interrupt_phase_=1;
            next_interrupt_cycle_+=SpaceInvadersTiming::Rst1ToRst2Cycles;
        }else{
            // The second interrupt is generated at displayed scanline 224 and supplies RST 2.
            cpu_.requestInterrupt(0xd7);
            interrupt_phase_=0;
            video_.render(memory_,flip_screen_);
            ++frame_counter_;
            next_interrupt_cycle_+=SpaceInvadersTiming::Rst2ToRst1Cycles;
        }
    }
}
int Emulator::stepInstruction(){
    if(!rom_loaded_)return 0;
    int cycles=cpu_.step();if(cycles<=0)return cycles;
    audio_.tick(cycles);machine_cycle_+=u64(cycles);serviceTimedEvents();
    if(machine_cycle_>=watchdog_deadline_cycle_) watchdogReset();
    return cycles;
}
void Emulator::runFrame(){ if(!rom_loaded_)return;u64 target=frame_counter_+1;while(frame_counter_<target){if(stepInstruction()<=0)break;} }
void Emulator::runFrames(u64 n){for(u64 i=0;i<n&&rom_loaded_;++i)runFrame();}
}

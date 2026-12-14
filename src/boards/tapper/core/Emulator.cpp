#include "Emulator.h"
#include "../rom/EmbeddedTapperROM.h"
namespace board_tapper {
Emulator::Emulator():loaded_(false),mainCycles_(0),soundCycles_(0),frame_(0),nextHalfFrame_(0),lastWatchdogWrites_(0),watchdogVblanks_(0){maincpu_.connectBus(&bus_);maincpu_.connectTimingObserver(this);soundcpu_.connectBus(&ssio_);bus_.connect(&input_,&video_,&ssio_,&maincpu_,&ctc_,[this](){syncSound();});ssio_.connect(&soundcpu_,&audio_,&input_);}
bool Emulator::loadEmbeddedRomSet(std::string&e){TapperRomImages r;if(!loadEmbeddedTapperROM(r,e))return false;if(!bus_.installROM(r.maincpu)||!ssio_.installROM(r.soundcpu)){e="Internal ROM region install failed.";return false;}video_.setBackgroundROM(r.background);video_.setSpriteROM(r.sprites);audio_.setModulationProm(r.ssioProm);loaded_=true;coldReset(true);return true;}
void Emulator::coldReset(bool cold){maincpu_.reset();soundcpu_.reset();ctc_.reset();bus_.reset(cold);ssio_.reset(cold);audio_.reset();if(cold){input_.reset();mainCycles_=soundCycles_=frame_=0;}else input_.releaseMomentaryInputs();video_.reset(cold);nextHalfFrame_=mainCycles_+83333;lastWatchdogWrites_=bus_.watchdogWrites();watchdogVblanks_=0; // corrected per-frame when runFrame starts
}
void Emulator::reset(){if(loaded_)coldReset(false);}void Emulator::powerCycle(){if(loaded_)coldReset(true);}
void Emulator::updateMainIrq(){if(ctc_.irqLine())maincpu_.requestIrq(0);else maincpu_.clearIrq();}
void Emulator::onCpuTStates(int t){u64 before=mainCycles_;mainCycles_+=t;ctc_.tick(t);audio_.tickMainCycles(t);if(before<nextHalfFrame_&&mainCycles_>=nextHalfFrame_){ctc_.trigger(2,true);ctc_.trigger(2,false);}updateMainIrq();}

void Emulator::updateWatchdog(){
    const u64 writes=bus_.watchdogWrites();
    if(writes!=lastWatchdogWrites_){lastWatchdogWrites_=writes;watchdogVblanks_=0;return;}
    if(++watchdogVblanks_>=16){coldReset(false);}
}
void Emulator::syncSound(){u64 target=(mainCycles_*2)/5;while(soundCycles_<target){int c=soundcpu_.step();if(c<=0)break;soundCycles_+=c;ssio_.advanceCpuCycles(c);}}
int Emulator::stepInstruction(){int c=maincpu_.step();syncSound();return c;}
void Emulator::runFrame(){if(!loaded_)return;u64 start=(frame_*5000000ULL)/30ULL;u64 end=((frame_+1)*5000000ULL)/30ULL;u64 mid=start+((end-start)/2);nextHalfFrame_=mid;ctc_.trigger(2,true);ctc_.trigger(2,false);ctc_.trigger(3,true);ctc_.trigger(3,false);updateMainIrq();while(mainCycles_<end)stepInstruction();video_.render(bus_.videoRam(),bus_.spriteRam(),bus_.cocktailFlip());++frame_;updateWatchdog();}
}

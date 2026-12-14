// Created by Jacob Hodgkins
#include "Emulator.h"
#include "Timing.h"
namespace board_pacpal {
Emulator::Emulator():main_(false),sub_(true),loaded_(false),frames_(0),last_watchdog_(0),watchdog_age_(0),main_deadline_(0),sub_deadline_(0){main_.connect(&bus_);sub_.connect(&bus_);bus_.connect(&rom_,&audio_,&input_,&main_,&sub_);}
bool Emulator::loadEmbeddedRomSet(std::string&error){if(!rom_.loadEmbedded(error))return false;loaded_=true;video_.configure(rom_.tiles(),rom_.sprites(),rom_.paletteProm(),rom_.charLookup(),rom_.spriteLookup());audio_.setWaveformPROM(rom_.waveformProm());reset();return true;}
void Emulator::reset(){if(!loaded_)return;input_.reset();audio_.reset();audio_.setWaveformPROM(rom_.waveformProm());bus_.reset();main_.setResetLine(false);main_.reset();sub_.reset();sub_.setResetLine(true);frames_=0;last_watchdog_=0;watchdog_age_=0;main_deadline_=sub_deadline_=0;video_.reset();}
void Emulator::runMainTo(u64 target){while(main_.totalCycles()<target){audio_.tick(main_.step());}}
void Emulator::runSubTo(u64 target){while(sub_.totalCycles()<target)sub_.step();}
void Emulator::runFrame(){
 if(!loaded_) return;
 const u64 m0=main_deadline_,s0=sub_deadline_;
 for(unsigned line=0;line<unsigned(SuperPacTiming::VTotal);++line){
  const u64 ml=m0+u64(line)*SuperPacTiming::CyclesPerLine,sl=s0+u64(line)*SuperPacTiming::CyclesPerLine;
  if(line==unsigned(SuperPacTiming::VBlankStartLine)){
   // The watchdog's VBLANK counter and the board IRQs are clocked at the
   // start of VBLANK. A normal 0x8000 watchdog write reloads the 8-VBLANK
   // counter. Expiration performs a machine soft reset, not a power cycle.
   if(bus_.watchdogWrites()!=last_watchdog_){last_watchdog_=bus_.watchdogWrites();watchdog_age_=0;}
   // MAME reloads the watchdog to 8 on the write, then this same VBLANK
   // callback decrements it. Count the current VBLANK even after a reload.
   if(++watchdog_age_>=8){
    bus_.softReset();main_.reset();sub_.reset();sub_.setResetLine(true);
    watchdog_age_=0;last_watchdog_=bus_.watchdogWrites();main_deadline_=sub_deadline_=0;
    return;
   }
   video_.render(bus_.videoRam(),bus_.workRam(),bus_.flip());
   if(bus_.mainIrqEnabled())main_.setIRQ(true);
   if(bus_.subIrqEnabled())sub_.setIRQ(true);
   // The custom I/O command executes 50 us after VBLANK starts. At the
   // 1.536 MHz CPU clock this is 76.8 cycles, so instruction-granular
   // scheduling reaches the first legal boundary at or after cycle 77.
   runMainTo(ml+SuperPacTiming::IoCommandDelayCycles);
   runSubTo(sl+SuperPacTiming::IoCommandDelayCycles);
   bus_.runCustomIO();
  }
  runMainTo(m0+u64(line+1)*SuperPacTiming::CyclesPerLine);
  runSubTo(s0+u64(line+1)*SuperPacTiming::CyclesPerLine);
 }
 main_deadline_=m0+SuperPacTiming::CyclesPerFrame;
 sub_deadline_=s0+SuperPacTiming::CyclesPerFrame;
 ++frames_;
}
}

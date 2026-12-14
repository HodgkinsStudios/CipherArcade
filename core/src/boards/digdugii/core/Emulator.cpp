// Created by Jacob Hodgkins

#include "Emulator.h"
#include <algorithm>
#include <limits>
namespace board_digdugii {
Emulator::Emulator():bus_(audio_,input_),mainCpu_(bus_.mainEndpoint()),subCpu_(bus_.subEndpoint()),romLoaded_(false),lastSubReset_(true),frameCounter_(0),machineCycle_(0),mainCycle_(0),subCycle_(0),maxActiveCpuSkew_(0),lastVideoSnapshotCycle_(0){}
bool Emulator::loadEmbeddedRomSet(std::string&error){if(!loadEmbeddedDigDug2ROM(rom_,error))return false;bus_.installROM(&rom_);video_.setROM(rom_);audio_.setWavePROM(rom_.soundProm);romLoaded_=true;reset();return true;}
void Emulator::reset(){if(!romLoaded_)return;input_.reset();audio_.reset();audio_.setWavePROM(rom_.soundProm);bus_.reset();mainCpu_.reset();subCpu_.reset();lastSubReset_=true;frameCounter_=machineCycle_=mainCycle_=subCycle_=maxActiveCpuSkew_=lastVideoSnapshotCycle_=0;video_.reset();video_.render(bus_.videoRam(),bus_.workRam(),bus_.scroll(),bus_.flip());}

void Emulator::runUntil(u64 target){
    // Run the two 6809Es at instruction-boundary granularity.  This keeps
    // shared-RAM, latch, reset and 15XX writes ordered to within one real 6809
    // instruction rather than allowing a coarse multi-dozen-cycle CPU skew.
    const u64 never=std::numeric_limits<u64>::max();
    while(true){
        const bool subActive=!bus_.subReset();
        if(lastSubReset_&&subActive){
            subCpu_.lineReset();
            subCycle_=std::min(mainCycle_,target);
            bus_.subEndpoint().setCycle(subCycle_);
            lastSubReset_=false;
        }else if(!lastSubReset_&&!subActive){
            lastSubReset_=true;
        }

        const u64 mt=(mainCycle_<target)?mainCycle_:never;
        const u64 st=(subActive&&subCycle_<target)?subCycle_:never;
        if(mt==never&&st==never)break;

        if(mt<=st){
            const u64 eventTime=mainCycle_;
            bus_.mainEndpoint().setCycle(eventTime);
            mainCpu_.setIRQ(bus_.mainIRQ());
            const int c=mainCpu_.step();
            mainCycle_+=static_cast<u64>(c);

            // A main-CPU latch write can release/assert the sub CPU during
            // this instruction.  Resolve it before the next scheduler event.
            if(lastSubReset_&&!bus_.subReset()){
                subCpu_.lineReset();
                subCycle_=eventTime;
                bus_.subEndpoint().setCycle(eventTime);
                lastSubReset_=false;
            }else if(!lastSubReset_&&bus_.subReset()){
                lastSubReset_=true;
            }
        }else{
            const u64 eventTime=subCycle_;
            bus_.subEndpoint().setCycle(eventTime);
            subCpu_.setIRQ(bus_.subIRQ());
            const int c=subCpu_.step();
            subCycle_+=static_cast<u64>(c);
            if(!lastSubReset_&&bus_.subReset())lastSubReset_=true;
        }

        if(!bus_.subReset()){
            const u64 skew=(mainCycle_>subCycle_)?(mainCycle_-subCycle_):(subCycle_-mainCycle_);
            maxActiveCpuSkew_=std::max(maxActiveCpuSkew_,skew);
        }
    }
    audio_.advanceCpuCycles(target);
    machineCycle_=target;
}

void Emulator::runFrame(){
    if(!romLoaded_)return;
    const u64 start=machineCycle_;
    const u64 vb=start+DigDug2Timing::VBlankStartCycle;
    const u64 io=vb+DigDug2Timing::NamcoIORunDelayCycles;
    const u64 end=start+DigDug2Timing::CpuCyclesPerFrame;

    runUntil(vb);

    // The real screen is updated at the *start* of VBlank, before the VBlank
    // callback asserts either 6809 IRQ.  Snapshot the just-finished visible
    // field here so CPU writes performed during VBlank belong to the next
    // frame rather than appearing one frame early.
    lastVideoSnapshotCycle_=vb;
    video_.render(bus_.videoRam(),bus_.workRam(),bus_.scroll(),bus_.flip());

    bus_.assertVBlankIRQs();
    runUntil(io);
    bus_.runCustomIO();
    runUntil(end);
    ++frameCounter_;
}
}

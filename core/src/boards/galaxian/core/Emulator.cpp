// Created by Jacob Hodgkins.
#include "Emulator.h"
#include "../rom/EmbeddedGalaxianROM.h"

namespace board_galaxian {
Emulator::Emulator():rom_loaded_(false),machine_cycle_(0),frame_counter_(0),
    next_scanline_cycle_(GalaxianTiming::CpuCyclesPerScanline),scanline_(0),
    last_watchdog_reads_(0),watchdog_age_(0),nmi_line_asserted_(false){
    cpu_.connectBus(&bus_);
    cpu_.connectTimingObserver(this);
    bus_.connectDevices(&input_,&audio_,&video_);
}

bool Emulator::loadEmbeddedRomSet(std::string& error){
    EmbeddedGalaxianSet set;
    if(!loadEmbeddedGalaxianSet(set,error)) return false;
    bus_.installProgramROM(set.program);
    video_.setGraphicsROM(set.graphics);
    video_.setColorPROM(set.colorProm);
    rom_loaded_=true;
    coldReset(true);
    return true;
}

void Emulator::coldReset(bool clearRam){
    cpu_.reset();
    bus_.reset(clearRam);
    video_.reset();
    audio_.reset();
    input_.releaseMomentaryInputs();
    machine_cycle_=0;
    frame_counter_=0;
    next_scanline_cycle_=GalaxianTiming::CpuCyclesPerScanline;
    scanline_=0;
    bus_.setRasterPosition(0,0);
    last_watchdog_reads_=bus_.watchdogReads();
    watchdog_age_=0;
    nmi_line_asserted_=false;
}

void Emulator::reset(){if(rom_loaded_)coldReset(false);}

void Emulator::finishScanline(int line){
    // If no mid-line video-affecting write already froze this line, draw it now.
    if(line>=GalaxianTiming::VisibleFirstScanline&&line<=GalaxianTiming::VisibleLastScanline)
        video_.renderScanlineOnce(line,bus_.videoRam(),bus_.objectRam());

    // VBLANK begins immediately after visible line 239, matching the hardware
    // screen callback at VBSTART=240.
    if(line==GalaxianTiming::VisibleLastScanline){
        // Galaxian's 6F flip-flop asserts the Z80 NMI input at VBLANK. NMI is
        // edge-sensitive, so a continuously asserted line must not retrigger on
        // subsequent frames. The game clears the flip-flop through the NMI-ON
        // latch; we model that electrical line state explicitly.
        if(bus_.irqEnabled() && !nmi_line_asserted_){
            cpu_.requestNmi();
            nmi_line_asserted_=true;
        }

        const u64 wr=bus_.watchdogReads();
        if(wr==last_watchdog_reads_) ++watchdog_age_;
        else {watchdog_age_=0;last_watchdog_reads_=wr;}

        // Physical watchdog is eight VBLANK periods. RAM/ROM remain installed;
        // machine latches/video/audio reset while raster timing keeps running.
        if(watchdog_age_>=8){
            cpu_.reset();
            bus_.reset(false);
            video_.reset();
            audio_.reset();
            watchdog_age_=0;
            last_watchdog_reads_=bus_.watchdogReads();
            nmi_line_asserted_=false;
        }
    }

    if(line==GalaxianTiming::VerticalTotal-1){
        video_.finishFrame();
        ++frame_counter_;
    }
}

void Emulator::onCpuTStates(int tstates){
    // Holding NMI-ON low presets/clears the interrupt flip-flop immediately.
    // Observe the board latch between CPU bus cycles so the next VBLANK can
    // produce a new NMI edge only after software has released it again.
    if(!bus_.irqEnabled()) nmi_line_asserted_=false;
    audio_.tick(tstates);
    machine_cycle_+=static_cast<u64>(tstates);

    while(machine_cycle_>=next_scanline_cycle_){
        finishScanline(scanline_);
        scanline_=(scanline_+1)%GalaxianTiming::VerticalTotal;
        next_scanline_cycle_+=GalaxianTiming::CpuCyclesPerScanline;
    }

    const u64 inFrame=machine_cycle_%GalaxianTiming::CpuCyclesPerFrame;
    const int rasterY=static_cast<int>(inFrame/GalaxianTiming::CpuCyclesPerScanline);
    const int cyclesIntoLine=static_cast<int>(inFrame%GalaxianTiming::CpuCyclesPerScanline);
    // MAME expands each 6.144 MHz logical pixel to three master-clock pixels.
    // One CPU T-state spans two logical pixels = six master-clock screen pixels.
    const int rasterMasterX=cyclesIntoLine*6;
    bus_.setRasterPosition(rasterY,rasterMasterX);
}

void Emulator::runFrame(){
    if(!rom_loaded_) return;
    const u64 target=frame_counter_+1;
    while(frame_counter_<target) cpu_.step();
}
} // namespace board_galaxian

// Created by Jacob Hodgkins

#include "Emulator.h"
#include "Timing.h"
#include <algorithm>
#include <fstream>

namespace board_qbert {

Emulator::Emulator() : rom_loaded_(false), output_latch_(0), frame_counter_(0), machine_cycle_(0), watchdog_writes_(0), watchdog_vblanks_(0), cpu_cycle_debt_(0) {
    cpu_.connectBus(this);
    nvram_.fill(0xff); workram_.fill(0); spriteram_.fill(0); videoram_.fill(0); charram_.fill(0);
}

bool Emulator::loadEmbeddedRomSet(std::string& error) {
    if(!loadEmbeddedQBertROM(rom_,error)) return false;
    video_.setBackgroundROM(rom_.bg);
    video_.setSpriteROM(rom_.sprites);
    audio_.setSoundROM(rom_.sound);
    rom_loaded_=true;
    reset();
    error.clear();
    return true;
}

bool Emulator::loadNvramFile(const std::string& path) {
    std::ifstream f(path.c_str(),std::ios::binary);
    if(!f) return false;
    f.read(reinterpret_cast<char*>(nvram_.data()),static_cast<std::streamsize>(nvram_.size()));
    return f.gcount()==static_cast<std::streamsize>(nvram_.size());
}

bool Emulator::saveNvramFile(const std::string& path) const {
    std::ofstream f(path.c_str(),std::ios::binary|std::ios::trunc);
    if(!f) return false;
    f.write(reinterpret_cast<const char*>(nvram_.data()),static_cast<std::streamsize>(nvram_.size()));
    return !!f;
}

void Emulator::reset() {
    cpu_.reset();
    // NVRAM is battery backed and intentionally survives reset/power-style reset.
    workram_.fill(0); spriteram_.fill(0); videoram_.fill(0); charram_.fill(0);
    input_.releaseMomentaryInputs();
    video_.reset(); audio_.reset();
    output_latch_=0; frame_counter_=0; machine_cycle_=0; watchdog_writes_=0; watchdog_vblanks_=0; cpu_cycle_debt_=0;
}

u8 Emulator::cpuRead8(u32 address) {
    const u16 a=static_cast<u16>(address); // board global mask
    if(a<0x1000) return nvram_[a];
    if(a<0x3000) return workram_[a-0x1000];
    if(a>=0x3800 && a<0x4000) return videoram_[(a-0x3800)&0x3ff];
    if(a>=0x4000 && a<0x5000) return charram_[a-0x4000];
    if(a>=0x5800 && a<0x6000) {
        switch(a&7) {
            case 0:return input_.readDSW();
            case 1:return input_.readIN1();
            case 2:return input_.readIN2();
            case 3:return input_.readIN3();
            case 4:return input_.readIN4();
            default:return 0xff;
        }
    }
    if(a>=0x6000) return rom_.main[a];
    // Sprite RAM is write-only on the board; palette is also write-only here.
    return 0xff;
}

void Emulator::writeOutput(u8 v) {
    const bool oldKnock=(output_latch_&0x20)!=0,newKnock=(v&0x20)!=0;
    output_latch_=v;
    video_.setOutput(static_cast<u8>(v&0x07));
    if(newKnock&&!oldKnock) audio_.triggerKnocker();
}

void Emulator::cpuWrite8(u32 address,u8 value) {
    const u16 a=static_cast<u16>(address);
    if(a<0x1000){nvram_[a]=value;return;}
    if(a<0x3000){workram_[a-0x1000]=value;return;}
    if(a>=0x3000&&a<0x3800){spriteram_[(a-0x3000)&0xff]=value;return;}
    if(a>=0x3800&&a<0x4000){videoram_[(a-0x3800)&0x3ff]=value;return;}
    if(a>=0x4000&&a<0x5000){charram_[a-0x4000]=value;return;}
    if(a>=0x5000&&a<0x5800){video_.paletteWrite((a-0x5000)&0x1f,value);return;}
    if(a>=0x5800&&a<0x6000){switch(a&7){case 0:++watchdog_writes_;watchdog_vblanks_=0;break;case 1:break;case 2:audio_.writeCommand(value);break;case 3:writeOutput(value);break;default:break;}return;}
}

void Emulator::executeCycles(int target) {
    // Instructions are atomic, so a raster boundary may be crossed by a handful
    // of cycles. Carry that overshoot into the next slice instead of letting it
    // accumulate and make the emulated CPU run progressively fast.
    int remaining=target+cpu_cycle_debt_;
    while(remaining>0) {
        int c=cpu_.step(); if(c<=0)c=1;
        remaining-=c; machine_cycle_+=static_cast<u64>(c); audio_.advanceMainCpuCycles(c);
    }
    cpu_cycle_debt_=remaining;
}

void Emulator::runFrame() {
    if(!rom_loaded_) return;
    // Since both the 8088 and pixel clock are exactly 5 MHz, raster pixel clocks
    // and CPU clocks share a convenient 1:1 timeline on this board.
    executeCycles(QBertTiming::VblankStartCpuCycle);
    cpu_.nmi();
    executeCycles(QBertTiming::CpuCyclesPerFrame-QBertTiming::VblankStartCpuCycle);
    video_.render(videoram_,spriteram_);
    ++frame_counter_;
    // Gottlieb watchdog is clocked by VBLANK and resets after 16 frames without
    // a service write. Normal Q*bert services it every frame.
    if(++watchdog_vblanks_>=16){
        const u64 frames=frame_counter_, cycles=machine_cycle_, writes=watchdog_writes_;
        reset();
        frame_counter_=frames; machine_cycle_=cycles; watchdog_writes_=writes;
    }
}

} // namespace board_qbert

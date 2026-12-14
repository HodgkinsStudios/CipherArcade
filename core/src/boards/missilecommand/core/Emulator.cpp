#include "Emulator.h"
#include "../rom/EmbeddedMissileROM.h"
#include <algorithm>
#include <fstream>

namespace board_missilecommand {

Emulator::Emulator()
    : rom_loaded_(false), frame_counter_(0), master_cycle_in_frame_(0), physical_scanline_(0),
      ctrld_(false), flipscreen_(false), irq_state_(false), irq_pin_(false), madsel_armed_(false),
      madsel_load_cycle_(0), wait_states_(0), watchdog_vblanks_(0),
      watchdog_reset_pending_(false), watchdog_reset_count_(0), watchdog_kick_count_(0) {
    rom_.fill(0xff); write_prom_.fill(0xff); cpu_.connectBus(this);
}

bool Emulator::loadEmbeddedRomSet(std::string& error) {
    if(!loadEmbeddedMissileROM(rom_,write_prom_,error)) return false;
    rom_loaded_=true; coldResetMachine(); return true;
}

void Emulator::coldResetMachine() {
    video_.reset(); audio_.reset(); input_.reset();
    frame_counter_=0; master_cycle_in_frame_=0; physical_scanline_=0;
    ctrld_=false; flipscreen_=false; irq_state_=true; irq_pin_=false;
    madsel_armed_=false; madsel_load_cycle_=0; wait_states_=0; watchdog_vblanks_=0;
    watchdog_reset_pending_=false; watchdog_reset_count_=0; watchdog_kick_count_=0;
    onScanlineStart(0);
    cpu_.reset();
}
void Emulator::reset() { if(rom_loaded_) coldResetMachine(); }

void Emulator::watchdogResetMachine() {
    // The watchdog resets the CPU/machine reset path, but does not erase the
    // bitmap RAM or rewrite the output/palette latches.  POKEY has no hardware
    // reset pin; its device reset path does not clear the audio registers.
    // Preserve those board states and reset the IRQ/MADSEL state that the
    // Missile driver explicitly resets.  The seven 6502 reset cycles continue
    // to advance the raster/POKEY through the normal bus callbacks.
    watchdog_reset_pending_=false;
    watchdog_vblanks_=0;
    ++watchdog_reset_count_;
    irq_state_=false;
    irq_pin_=false;
    madsel_armed_=false;
    madsel_load_cycle_=0;
    wait_states_=0;
    cpu_.reset();
}

int Emulator::effectiveV() const {
    if(!flipscreen_) return physical_scanline_&0xff;
    return (256-(physical_scanline_&0xff))&0xff;
}

bool Emulator::hdir() const { return input_.horizontalDirection(flipscreen_); }
bool Emulator::vdir() const { return input_.verticalDirection(flipscreen_); }

void Emulator::onScanlineStart(int physical) {
    physical_scanline_=physical&0xff;
    const int v=effectiveV();
    const bool edge=flipscreen_ ? ((v&0x1f)==0x10) : ((v&0x1f)==0x00);
    if(edge) irq_state_=((~v)&0x20)!=0;
    if(v==0) {
        ++watchdog_vblanks_;
        if(watchdog_vblanks_>=8) {
            // Defer the reset to the current 6502 instruction boundary so a
            // bus callback never recursively resets the CPU that called it.
            watchdog_reset_pending_=true;
        }
    }
}

void Emulator::onScanlineComplete(int physical) {
    video_.renderScanline(physical,flipscreen_);
}

void Emulator::tick6502Cycle() {
    const int v=effectiveV();
    const int masterPerCpu=(v>=224)?16:8;
    audio_.tickPokeyClocks(masterPerCpu/8);
    const u64 old=master_cycle_in_frame_;
    master_cycle_in_frame_+=static_cast<u64>(masterPerCpu);
    const int oldLine=static_cast<int>(old/640u);
    int newLine=static_cast<int>(master_cycle_in_frame_/640u);
    if(newLine!=oldLine) {
        onScanlineComplete(oldLine&0xff);
        if(newLine>=256) {
            master_cycle_in_frame_-=static_cast<u64>(256*640);
            ++frame_counter_;
            input_.advanceTrackballOneFrame();
            newLine=0;
        }
        onScanlineStart(newLine&0xff);
    }
}

bool Emulator::madselActive() {
    if(!madsel_armed_) return false;
    const u64 now=cpu_.totalCycles();
    if(now-madsel_load_cycle_==5) { madsel_armed_=false; return true; }
    return false;
}
void Emulator::armMadselIfNeeded(u8 data,bool opcodeFetch) {
    if(opcodeFetch && !irq_pin_ && ((data&0x1f)==0x01)) {
        madsel_armed_=true; madsel_load_cycle_=cpu_.totalCycles();
    }
}

u8 Emulator::madselRead(u16 offset) {
    u8 result=0xff;
    u16 a=static_cast<u16>(offset>>2);
    u8 mask=static_cast<u8>(0x11u<<(offset&3));
    u8 d=video_.vram()[a&0x3fff]&mask;
    if((d&0xf0)==0) result&=~0x80;
    if((d&0x0f)==0) result&=~0x40;
    if((offset&0xe000)==0xe000) {
        a=MissileVideo::bit3Address(offset);
        mask=static_cast<u8>(1u<<(offset&7));
        if((video_.vram()[a&0x3fff]&mask)==0) result&=~0x20;
        ++wait_states_;
    }
    return result;
}

void Emulator::madselWrite(u16 offset,u8 data) {
    static const u8 lookup[4]={0x00,0x0f,0xf0,0xff};
    u16 a=static_cast<u16>(offset>>2);
    u8 d=lookup[data>>6];
    u8 mask=write_prom_[(offset&7)|0x10];
    u8& cell=video_.vram()[a&0x3fff];
    cell=static_cast<u8>((cell&mask)|(d&~mask));
    if((offset&0xe000)==0xe000) {
        a=MissileVideo::bit3Address(offset);
        d=(data&0x20)?0xff:0x00;
        mask=write_prom_[(offset&7)|0x18];
        u8& cell3=video_.vram()[a&0x3fff];
        cell3=static_cast<u8>((cell3&mask)|(d&~mask));
        ++wait_states_;
    }
}

u8 Emulator::mappedRead(u16 addr) {
    addr&=0x7fff;
    if(addr<=0x3fff) return video_.vram()[addr];
    if(addr>=0x4000&&addr<=0x47ff) { audio_.setAllPot(input_.readR8()); return audio_.read(static_cast<u8>(addr&0x0f)); }
    if(addr>=0x4800&&addr<=0x48ff) {
        if(ctrld_) return static_cast<u8>((input_.trackY(flipscreen_)<<4)|input_.trackX(flipscreen_));
        return input_.readIN0();
    }
    if(addr>=0x4900&&addr<=0x49ff) return input_.readIN1(effectiveV()<24,hdir(),vdir());
    if(addr>=0x4a00&&addr<=0x4aff) return input_.readR10();
    if(addr>=0x5000) return rom_[addr];
    return 0xff;
}

void Emulator::mappedWrite(u16 addr,u8 value) {
    addr&=0x7fff;
    if(addr<=0x3fff) { video_.vram()[addr]=value; return; }
    if(addr>=0x4000&&addr<=0x47ff) { audio_.write(static_cast<u8>(addr&0x0f),value); return; }
    if(addr>=0x4800&&addr<=0x48ff) { ctrld_=(value&1)!=0; flipscreen_=(value&0x40)==0; return; }
    if(addr>=0x4b00&&addr<=0x4bff) { video_.writePalette(static_cast<u8>(addr&7),value); return; }
    if(addr>=0x4c00&&addr<=0x4cff) { watchdog_vblanks_=0; ++watchdog_kick_count_; return; }
    if(addr>=0x4d00&&addr<=0x4dff) { irq_state_=false; return; }
}

u8 Emulator::read6502(u16 address,bool opcodeFetch) {
    if(opcodeFetch && irq_state_!=irq_pin_) irq_pin_=irq_state_;
    u8 data;
    if(madselActive()) data=madselRead(address);
    else data=mappedRead(address);
    armMadselIfNeeded(data,opcodeFetch);
    return data;
}
void Emulator::write6502(u16 address,u8 value) {
    if(madselActive()) madselWrite(address,value); else mappedWrite(address,value);
}

void Emulator::runFrame() {
    if(!rom_loaded_) return;
    const u64 target=frame_counter_+1;
    while(frame_counter_<target) {
        cpu_.step();
        if(watchdog_reset_pending_) watchdogResetMachine();
    }
}

bool Emulator::saveFramebufferPPM(const std::string& path,std::string& error) const {
    std::ofstream out(path.c_str(),std::ios::binary);
    if(!out) { error="Could not open framebuffer output"; return false; }
    out<<"P6\n"<<MissileVideo::NativeWidth<<" "<<MissileVideo::NativeHeight<<"\n255\n";
    const std::vector<u32>& fb=video_.framebuffer();
    for(std::size_t i=0;i<fb.size();++i) { char b[3]={char((fb[i]>>16)&255),char((fb[i]>>8)&255),char(fb[i]&255)}; out.write(b,3); }
    if(!out) { error="Failed writing framebuffer"; return false; }
    error.clear(); return true;
}

} // namespace board_missilecommand

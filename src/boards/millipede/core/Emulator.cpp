// Created by Jacob Hodgkins
#include "Emulator.h"
#include "../rom/EmbeddedMillipedeROM.h"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <sys/stat.h>

namespace board_millipede {
Emulator::Emulator():rom_loaded_(false),irq_line_(false),machine_cycle_(0),frame_counter_(0),next_scanline_cycle_(0),next_frame_cycle_(0),scanline_(0),last_watchdog_writes_(0),watchdog_vblanks_(0){
    bus_.attach(&input_,&video_,&audio_);cpu_.attach(&bus_);
}

bool Emulator::loadEmbeddedRomSet(std::string& error){
    RomSet r;if(!loadEmbeddedMillipedeROM(r,error))return false;
    const std::vector<u8> prg=r.assembledProgramROM(),gfx=r.assembledGraphicsROM();
    if(prg.size()!=0x4000||gfx.size()!=0x1000){error="Embedded Millipede ROM assembly failed.";return false;}
    if(!bus_.installProgram(prg)){error="Could not install 16 KiB Millipede program ROM.";return false;}
    video_.setGfx(gfx);roms_=r;rom_loaded_=true;powerCycle();error.clear();return true;
}

void Emulator::resetState(bool cold){
    if(cold){input_.reset();video_.reset();audio_.reset();machine_cycle_=0;frame_counter_=0;scanline_=0;next_scanline_cycle_=0;next_frame_cycle_=MillipedeTiming::CpuCyclesPerFrame;}
    bus_.reset(cold);irq_line_=false;cpu_.setIrqLine(false);cpu_.reset();
    last_watchdog_writes_=bus_.watchdogWrites();watchdog_vblanks_=0;
    if(cold){bus_.setVblank(false);scanlineEvent(0);next_scanline_cycle_=MillipedeTiming::CpuCyclesPerScanline;}
}
void Emulator::reset(){if(rom_loaded_)resetState(false);}
void Emulator::powerCycle(){if(rom_loaded_)resetState(true);}

void Emulator::scanlineEvent(int line){
    if(line==240){bus_.setVblank(true);vblankEvent();}
    if(line==0)bus_.setVblank(false);
    if((line&16)!=0){
        const bool level=(((line-1)&32)!=0);
        irq_line_=level;cpu_.setIrqLine(irq_line_);
    }
}

void Emulator::vblankEvent(){
    if(bus_.watchdogWrites()!=last_watchdog_writes_){last_watchdog_writes_=bus_.watchdogWrites();watchdog_vblanks_=0;}
    if(++watchdog_vblanks_>=8){
        // Watchdog resets CPU/latches but does not erase RAM/EAROM or stop raster.
        bus_.reset(false);irq_line_=false;cpu_.setIrqLine(false);cpu_.reset();watchdog_vblanks_=0;last_watchdog_writes_=bus_.watchdogWrites();
    }
}

void Emulator::advanceBoard(int cycles){
    if(cycles<=0)return;
    const u64 target=machine_cycle_+static_cast<u64>(cycles);
    while(next_scanline_cycle_<=target){
        const int delta=static_cast<int>(next_scanline_cycle_-machine_cycle_);
        if(delta>0){audio_.tick(delta);input_.advanceCycles(delta,bus_.flipScreen());}
        machine_cycle_=next_scanline_cycle_;
        scanline_=(scanline_+1)%MillipedeTiming::TotalScanlines;
        scanlineEvent(scanline_);
        next_scanline_cycle_+=MillipedeTiming::CpuCyclesPerScanline;
    }
    const int rem=static_cast<int>(target-machine_cycle_);if(rem>0){audio_.tick(rem);input_.advanceCycles(rem,bus_.flipScreen());}machine_cycle_=target;
    while(machine_cycle_>=next_frame_cycle_){++frame_counter_;next_frame_cycle_+=MillipedeTiming::CpuCyclesPerFrame;}
}

int Emulator::stepInstruction(){
    if(!rom_loaded_)return 0;
    cpu_.setIrqLine(irq_line_);
    const int base=cpu_.step();
    if(bus_.consumeIrqAck()){irq_line_=false;cpu_.setIrqLine(false);}
    const int wait=bus_.takeWaitCycles();
    advanceBoard(base+wait);
    return base+wait;
}

void Emulator::runFrame(){
    if(!rom_loaded_)return;
    input_.advanceFrame();
    const u64 target=(frame_counter_+1)*MillipedeTiming::CpuCyclesPerFrame;
    while(machine_cycle_<target)stepInstruction();
    video_.render(bus_.videoRam(),bus_.spriteRam(),bus_.flipScreen());
}
void Emulator::runFrames(u64 n){for(u64 i=0;i<n;++i)runFrame();}

bool Emulator::loadEaromFile(const std::string& path,std::string& error){
    error.clear();
    struct stat info;
    if(::stat(path.c_str(),&info)!=0){
        // First run is normal: an absent NVRAM file means a factory-fresh
        // ER2055 containing all ones.
        if(errno==ENOENT)return true;
        error="Could not stat EAROM file: "+path;
        return false;
    }
    std::ifstream in(path.c_str(),std::ios::binary);
    if(!in){error="Could not open EAROM file: "+path;return false;}
    std::array<u8,64> bytes{};
    in.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    if(in.gcount()!=static_cast<std::streamsize>(bytes.size())){
        error="EAROM file must be exactly 64 bytes: "+path;
        return false;
    }
    char extra=0;
    if(in.read(&extra,1)){
        error="EAROM file must be exactly 64 bytes: "+path;
        return false;
    }
    bus_.setEaromData(bytes);
    return true;
}

bool Emulator::saveEaromFile(const std::string& path,std::string& error)const{
    error.clear();
    const std::size_t slash=path.find_last_of('/');
    if(slash!=std::string::npos){
        const std::string dir=path.substr(0,slash);
        std::string current;
        std::size_t pos=0;
        if(!dir.empty()&&dir[0]=='/'){current="/";pos=1;}
        while(pos<=dir.size()){
            const std::size_t next=dir.find('/',pos);
            const std::string part=dir.substr(pos,next==std::string::npos?std::string::npos:next-pos);
            if(!part.empty()){
                if(current.size()>1&&current.back()!='/')current+='/';
                current+=part;
                if(::mkdir(current.c_str(),0755)!=0&&errno!=EEXIST){
                    error="Could not create EAROM directory: "+current;
                    return false;
                }
            }
            if(next==std::string::npos)break;
            pos=next+1;
        }
    }
    const std::string temp=path+".tmp";
    {
        std::ofstream out(temp.c_str(),std::ios::binary|std::ios::trunc);
        if(!out){error="Could not write EAROM file: "+temp;return false;}
        const std::array<u8,64>& bytes=bus_.earomData();
        out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
        if(!out){error="Failed while writing EAROM file: "+temp;return false;}
    }
    if(std::rename(temp.c_str(),path.c_str())!=0){
        std::remove(temp.c_str());
        error="Could not replace EAROM file: "+path;
        return false;
    }
    return true;
}
}

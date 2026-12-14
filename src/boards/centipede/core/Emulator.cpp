// Created by Jacob Hodgkins
#include "Emulator.h"
#include "Timing.h"
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <sys/stat.h>
#include <sys/types.h>

namespace {
bool ensureDirectory(const std::string& dir){
    if(dir.empty())return true;
    struct stat st;
    if(::stat(dir.c_str(),&st)==0)return S_ISDIR(st.st_mode);
    const std::size_t slash=dir.find_last_of('/');
    if(slash!=std::string::npos&&slash>0){if(!ensureDirectory(dir.substr(0,slash)))return false;}
    if(::mkdir(dir.c_str(),0755)==0)return true;
    return errno==EEXIST;
}
bool ensureDirectoryForFile(const std::string& path){
    const std::size_t slash=path.find_last_of('/');
    return slash==std::string::npos?true:ensureDirectory(path.substr(0,slash));
}
}
namespace board_centipede {
Emulator::Emulator(){bus_.attach(&input_,&video_,&pokey_);cpu_.attachBus(&bus_);}
bool Emulator::loadEmbeddedRomSet(std::string& error){if(!rom_.loadEmbedded(error))return false;bus_.installProgram(rom_.program());if(!video_.loadGraphics(rom_.graphics().data(),rom_.graphics().size())){error="Could not install Centipede graphics ROMs";return false;}loaded_=true;reset();return true;}
bool Emulator::loadEaromFile(const std::string& path,std::string& error){
    error.clear();
    std::ifstream f(path.c_str(),std::ios::binary);
    if(!f){return true;} // first launch: erased EAROM already supplied by Bus
    std::array<u8,64> data{};
    f.read(reinterpret_cast<char*>(data.data()),data.size());
    if(f.gcount()!=static_cast<std::streamsize>(data.size())){error="EAROM file has the wrong size: "+path;return false;}
    char extra=0;if(f.read(&extra,1)){error="EAROM file has the wrong size: "+path;return false;}
    bus_.setEarom(data);return true;
}
bool Emulator::saveEaromFile(const std::string& path,std::string& error)const{
    error.clear();if(!ensureDirectoryForFile(path)){error="Could not create EAROM configuration directory";return false;}
    const std::string tmp=path+".tmp";
    {std::ofstream f(tmp.c_str(),std::ios::binary|std::ios::trunc);if(!f){error="Could not write EAROM file: "+tmp;return false;}const auto& data=bus_.earom();f.write(reinterpret_cast<const char*>(data.data()),data.size());if(!f){error="Failed while writing EAROM file";return false;}}
    if(std::rename(tmp.c_str(),path.c_str())!=0){std::remove(tmp.c_str());error="Could not replace EAROM file: "+path;return false;}return true;
}
void Emulator::reset(){if(!loaded_)return;bus_.reset();bus_.installProgram(rom_.program());input_.reset();video_.reset();video_.loadGraphics(rom_.graphics().data(),rom_.graphics().size());pokey_.reset();audio_.reset();frames_=machineCycles_=0;watchdogFrames_=0;watchdogResets_=0;cpu_.reset();}
void Emulator::dispatchIrqForScanline(int scan){if(scan&16)cpu_.setIRQ(((scan-1)&32)!=0);}
int Emulator::stepInstruction(){if(!loaded_)return 0;int c=cpu_.step();if(c>0){machineCycles_+=c;pokey_.advanceCycles(c,audio_);if(bus_.consumeIrqAck())cpu_.setIRQ(false);}return c;}
void Emulator::runFrame(){
    if(!loaded_)return;
    const u64 start=frames_*u64(CentipedeTiming::CyclesPerFrame);
    const u64 end=(frames_+1)*u64(CentipedeTiming::CyclesPerFrame);
    int nextScan=0;
    u64 nextEvent=start;
    bool kicked=false;
    while(machineCycles_<end&&!cpu_.state().jammed){
        while(nextScan<CentipedeTiming::TotalScanlines&&machineCycles_>=nextEvent){
            // Host-synthesised trackball motion is advanced four times per
            // frame (240 Hz), matching the cadence at which Centipede samples
            // its 4-bit trackball counters closely enough to avoid wrap alias.
            if((nextScan&63)==0) input_.advanceControlSlice();
            dispatchIrqForScanline(nextScan);
            bus_.setVblank(nextScan>=CentipedeTiming::VisibleScanlines);
            nextScan+=16;
            nextEvent=start+(u64(nextScan)*u64(CentipedeTiming::CyclesPerFrame))/u64(CentipedeTiming::TotalScanlines);
        }
        const int c=stepInstruction();
        if(c<=0)break;
        if(bus_.consumeWatchdogKick())kicked=true;
    }
    if(kicked)watchdogFrames_=0;
    else if(++watchdogFrames_>=8){
        bus_.installProgram(rom_.program());
        cpu_.reset();
        cpu_.setIRQ(false);
        watchdogFrames_=0;
        ++watchdogResets_;
    }
    video_.render(bus_.videoRam(),bus_.spriteRam(),bus_.flipScreen());
    ++frames_;
}
void Emulator::runFrames(u64 n){for(u64 i=0;i<n&&loaded_;++i)runFrame();}
}

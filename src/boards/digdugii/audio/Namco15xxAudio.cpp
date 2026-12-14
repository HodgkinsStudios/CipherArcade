// Created by Jacob Hodgkins

#include "Namco15xxAudio.h"
#include <algorithm>
#include <cstring>
namespace board_digdugii {
Namco15xxAudio::Namco15xxAudio():capture_(CaptureCapacity){waveProm_.fill(0);signedWave_.fill(-8);reset();}

void Namco15xxAudio::reset(){
    regs_.fill(0);
    for(auto&v:voices_)v=Voice();
    enabled_=false;
    lastCpuCycle_=sampleCount_=captureBase_=outOfOrderSyncs_=0;
    captureStart_=captureSize_=0;
}

void Namco15xxAudio::setWavePROM(const std::array<u8,0x100>& p){
    waveProm_=p;
    for(std::size_t i=0;i<signedWave_.size();++i)
        signedWave_[i]=static_cast<s8>(static_cast<int>(waveProm_[i]&0x0f)-8);
}

void Namco15xxAudio::setEnabledAt(bool e,u64 absoluteCpuCycle){
    if(enabled_==e)return;
    advanceCpuCycles(absoluteCpuCycle);
    enabled_=e;
}

void Namco15xxAudio::applyRegisterWrite(u8 off,u8 data){
    off&=0x3f;
    regs_[off]=data;
    const int ch=off>>3;
    if(ch>=8)return;
    Voice&v=voices_[ch];
    switch(off&7){
        case 2:
            v.counter&=((1u<<18)-1u);
            v.counter|=static_cast<u32>(data&0x1f)<<18;
            break;
        case 3:
            v.volume=data&0xf;
            break;
        case 6:
            v.waveform=(data>>4)&7;
            [[fallthrough]];
        case 4:
        case 5:
            v.frequency=regs_[ch*8+4]|
                        (static_cast<u32>(regs_[ch*8+5])<<8)|
                        (static_cast<u32>(regs_[ch*8+6]&0xf)<<16);
            break;
        default:
            break;
    }
}

void Namco15xxAudio::writeRegister(u8 off,u8 data){
    off&=0x3f;
    if(regs_[off]==data)return;
    applyRegisterWrite(off,data);
}

void Namco15xxAudio::writeRegisterAt(u8 off,u8 data,u64 absoluteCpuCycle){
    off&=0x3f;
    // Match the reference device: identical writes do not force a stream update.
    if(regs_[off]==data)return;
    advanceCpuCycles(absoluteCpuCycle);
    applyRegisterWrite(off,data);
}

void Namco15xxAudio::pushCapture(s16 sample){
    if(capture_.empty())return;
    if(captureSize_<capture_.size()){
        const std::size_t at=(captureStart_+captureSize_)%capture_.size();
        capture_[at]=sample;
        ++captureSize_;
    }else{
        capture_[captureStart_]=sample;
        captureStart_=(captureStart_+1)%capture_.size();
        ++captureBase_;
    }
}

void Namco15xxAudio::renderOne(){
    int mix=0;
    if(enabled_){
        for(auto&v:voices_){
            if(v.volume){
                const u8 pos=static_cast<u8>((v.counter>>18)&0x1f);
                mix+=static_cast<int>(signedWave_[static_cast<u8>((v.waveform<<5)|pos)])*v.volume;
                // Reference 15XX behavior advances a voice only while it is
                // actively mixed (non-zero volume and global sound enabled).
                v.counter+=v.frequency;
            }
        }
    }
    // Eight voices are mixed against 1024 internal units: 32768/1024 = 32.
    mix*=32;
    mix=std::max(-32768,std::min(32767,mix));
    pushCapture(static_cast<s16>(mix));
    ++sampleCount_;
}

void Namco15xxAudio::advanceCpuCycles(u64 absoluteCpuCycle){
    if(absoluteCpuCycle<lastCpuCycle_){
        ++outOfOrderSyncs_;
        return;
    }
    // 1.536 MHz CPU clock / 8 = 192 kHz, so one internal sample every 8 CPU cycles.
    while(lastCpuCycle_+8<=absoluteCpuCycle){
        lastCpuCycle_+=8;
        renderOne();
    }
}

void Namco15xxAudio::copySamplesSince(u64 cursor,std::vector<s16>&out,u64&nextCursor)const{
    u64 start=cursor;
    if(start<captureBase_)start=captureBase_;
    const u64 end=captureBase_+captureSize_;
    if(start>end)start=end;
    const std::size_t count=static_cast<std::size_t>(end-start);
    out.resize(count);
    if(count){
        const std::size_t rel=static_cast<std::size_t>(start-captureBase_);
        const std::size_t firstIndex=(captureStart_+rel)%capture_.size();
        const std::size_t first=std::min(count,capture_.size()-firstIndex);
        std::memcpy(out.data(),capture_.data()+firstIndex,first*sizeof(s16));
        if(first<count)std::memcpy(out.data()+first,capture_.data(),(count-first)*sizeof(s16));
    }
    nextCursor=end;
}
}

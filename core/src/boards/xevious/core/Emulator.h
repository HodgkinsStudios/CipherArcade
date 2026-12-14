#pragma once
// Created by Jacob Hodgkins
#include "Types.h"
#include "../cpu/Z80.h"
#include "../cpu/Z80Bus.h"
#include "../video/XeviousVideo.h"
#include "../audio/XeviousAudio.h"
#include "../input/XeviousInput.h"
#include "../namco/XeviousCustomIO.h"
#include <array>
#include <vector>
#include <string>
namespace board_xevious {
class Emulator;
class XeviousBus : public Z80Bus {
public: XeviousBus():emu_(0),cpu_(0){} void attach(Emulator*e,int c){emu_=e;cpu_=c;}
 u8 read8(u16 a) override; void write8(u16 a,u8 v) override; u8 ioRead(u16) override{return 0xff;} void ioWrite(u16,u8) override{}
private: Emulator*emu_; int cpu_; };
class Emulator : public Z80TimingObserver {
public:
 Emulator(); bool loadEmbeddedRomSet(std::string& error); void reset(); void runFrame(); void runFrames(u64 n){while(n--)runFrame();}
 bool romLoaded() const{return rom_loaded_;} u64 frameCounter() const{return frame_counter_;}
 XeviousVideo& video(){return video_;} const XeviousVideo& video()const{return video_;}
 XeviousAudio& audio(){return audio_;} const XeviousAudio& audio()const{return audio_;}
 XeviousInput& input(){return input_;} const XeviousInput& input()const{return input_;}
 Z80& cpu(int i){return cpu_[i];} const Z80& cpu(int i)const{return cpu_[i];}
 const XeviousCustomIO& customIO() const{return custom_io_;}
 u8 busRead(int cpu,u16 a); void busWrite(int cpu,u16 a,u8 v);
 void onCpuTStates(int tstates) override;
private:
 friend class XeviousBus;
 bool install(std::string& error); u8 backgroundRead(u16 off)const;
 void runCpuBudget(int i,int cycles); void render();
 std::array<Z80,3> cpu_; std::array<XeviousBus,3> bus_; std::array<std::array<u8,0x4000>,3> rom_{};
 std::array<u8,0x800> work_{},sr1_{},sr2_{},sr3_{},fgc_{},bgc_{},fgv_{},bgv_{};
 std::vector<u8> bgdata_; XeviousVideo video_;XeviousAudio audio_;XeviousInput input_; XeviousCustomIO custom_io_;
 bool rom_loaded_=false,sub_reset_=true,irq1_=false,irq2_=false,sound_nmi_=false,flip_=false;
 u8 bs_[2]={0,0}; int bgx_=0,fgx_=0,bgy_=0,fgy_=0;u64 frame_counter_=0; std::array<int,3> cpu_cycle_balance_{{0,0,0}};
};
}

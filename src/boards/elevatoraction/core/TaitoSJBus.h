// Created by Jacob Hodgkins
#pragma once
#include "../cpu/Z80Bus.h"
#include "../input/ElevatorActionInput.h"
#include "../video/TaitoSJVideo.h"
#include "../audio/TaitoSJAudio.h"
#include "../mcu/TaitoSJMCU.h"
#include <array>
#include <vector>
namespace board_elevatoraction {
class TaitoSJBus : public Z80Bus {
public:
    TaitoSJBus();
    void configure(const std::vector<u8>& mainRom,const std::vector<u8>& gfx,ElevatorActionInput* in,TaitoSJVideo* vid,TaitoSJAudio* aud,TaitoSJMCU* mcu);
    void reset();
    // Taito driver-level machine reset: preserve RAM/shared video state.
    void machineSoftReset();
    u8 read8(u16 a) override; void write8(u16 a,u8 v) override; u8 ioRead(u16) override{return 0xff;} void ioWrite(u16,u8) override{}
    const u8* charRam()const{return char_.data();}const u8* vram(int i)const{return vram_[i].data();}const u8* colScroll()const{return col_.data();}const u8* spriteRam()const{return sprite_.data();}const u8* paletteRam()const{return palette_.data();}const u8* scroll()const{return scroll_.data();}const u8* colorbank()const{return colorbank_.data();}
    u8 videoMode()const{return video_mode_;}u8 videoPriority()const{return priority_;}
    u64 charGeneration()const{return char_generation_;} const std::array<u64,3>& vramGeneration()const{return vram_generation_;} u64 paletteGeneration()const{return palette_generation_;}
    u64 watchdogWrites()const{return watchdog_writes_;}u64 paletteWrites()const{return palette_writes_;}u64 charWrites()const{return char_writes_;}u64 videoModeWrites()const{return video_mode_writes_;}u64 pageWrites(int p)const{return page_writes_[p&255];}u64 d5Writes(int n)const{return d5_writes_[n&15];}bool bankSelected()const{return bank_;}bool coinLocked()const{return coin_locked_;}u8 workByte(u16 a)const{return (a>=0x8000&&a<0x8800)?work_[a-0x8000]:0xff;}
private:
    std::vector<u8> mainrom_,gfx_; ElevatorActionInput* input_;TaitoSJVideo* video_;TaitoSJAudio* audio_;TaitoSJMCU* mcu_;
    std::array<u8,0x800> work_;std::array<u8,0x3000> char_;std::array<std::array<u8,0x400>,3> vram_;std::array<u8,0x400> misc_;std::array<u8,0x100> col_;std::array<u8,0x100> sprite_;std::array<u8,0x80> palette_;std::array<u8,6> scroll_;std::array<u8,2> colorbank_;u8 gfxptr_[2];u8 priority_,video_mode_;bool bank_,coin_locked_;u64 watchdog_writes_,palette_writes_,char_writes_,video_mode_writes_;
    u64 char_generation_,palette_generation_;std::array<u64,3> vram_generation_;std::array<u64,256> page_writes_;std::array<u64,16> d5_writes_;
};

class TaitoSJSoundBus : public Z80Bus {
public:
    TaitoSJSoundBus();void configure(const std::vector<u8>& rom,TaitoSJAudio* audio);void reset();
    u8 read8(u16 a) override;void write8(u16 a,u8 v) override;u8 ioRead(u16) override{return 0xff;}void ioWrite(u16,u8) override{}
private:std::vector<u8> rom_;std::array<u8,0x400> ram_;TaitoSJAudio* audio_;
};
}

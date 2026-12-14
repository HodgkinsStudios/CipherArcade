#pragma once
#include "Types.h"
#include "../cpu/Rocket68Compat.h"
#include "../rom/SaintDragonRomSet.h"
#include "../input/SaintDragonInput.h"
#include "../video/SaintDragonVideo.h"
#include "../audio/SaintDragonAudio.h"
#include <array>
#include <string>
#include <vector>
namespace board_saintdragon {
class Emulator {
public:
    Emulator(); ~Emulator();
    bool loadEmbeddedRomSet(std::string& error); bool romLoaded()const{return loaded_;}
    void reset(); void runFrame(); void runFrames(u64 n){while(n--)runFrame();}
    SaintDragonVideo& video(){return video_;} const SaintDragonVideo& video()const{return video_;}
    SaintDragonAudio& audio(){return audio_;} const SaintDragonAudio& audio()const{return audio_;}
    SaintDragonInput& input(){return input_;} const SaintDragonInput& input()const{return input_;}
    u64 frameCounter()const{return frames_;}
private:
    static Emulator* active_;
    static u8 mainRead8cb(M68kCpu*,u32); static u16 mainRead16cb(M68kCpu*,u32); static u32 mainRead32cb(M68kCpu*,u32);
    static void mainWrite8cb(M68kCpu*,u32,u8); static void mainWrite16cb(M68kCpu*,u32,u16); static void mainWrite32cb(M68kCpu*,u32,u32);
    static u8 soundRead8cb(M68kCpu*,u32); static u16 soundRead16cb(M68kCpu*,u32); static u32 soundRead32cb(M68kCpu*,u32);
    static void soundWrite8cb(M68kCpu*,u32,u8); static void soundWrite16cb(M68kCpu*,u32,u16); static void soundWrite32cb(M68kCpu*,u32,u32);
    u8 mainRead8(u32);u16 mainRead16(u32);u32 mainRead32(u32);void mainWrite8(u32,u8);void mainWrite16(u32,u16);void mainWrite32(u32,u32);
    u8 soundRead8(u32);u16 soundRead16(u32);u32 soundRead32(u32);void soundWrite8(u32,u8);void soundWrite16(u32,u16);void soundWrite32(u32,u32);
    static u16 get16(const std::vector<u8>&v,u32 a); static u16 get16a(const std::array<u8,0x10000>&v,u32 a); static void put16(std::array<u8,0x10000>&v,u32 a,u16 x);
    void decryptD65006(); static u16 bitswap(u16 x,const int p[16]); u16 protectedRomRead(u32 a)const; void protectedRomWrite(u32 a,u16 v,u16 mask);
    void syncSoundAudioForIo(); void advanceSoundAudio(int cycles); void updateYmIrq();
    void writeActiveLayers(u16 value,u16 mask=0xffff); void writeScreenFlag(u16 value,u16 mask=0xffff);
    SaintDragonRomSet rom_; std::array<u8,0x10000> main_ram_{},sound_ram_{}; M68kCpu main_cpu_{},sound_cpu_{};
    SaintDragonVideo video_;SaintDragonAudio audio_;SaintDragonInput input_;
    bool loaded_=false,gate_active_=false,ym_irq_state_=false;std::array<u16,8> gate_hs_{};u16 sound_to_main_=0,main_to_sound_=0;u64 frames_=0;u64 sound_cycle_frac_=0;
    bool sound_slice_active_=false;int sound_slice_start_run_=0,sound_slice_budget_=0,sound_slice_audio_done_=0;
    int current_scanline_=-1;bool current_scanline_rendered_=false;
};
}

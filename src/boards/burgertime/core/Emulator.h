#pragma once
// Created by Jacob Hodgkins
#include "Types.h"
#include "Timing.h"
#include "../cpu/M6502.h"
#include "../input/BurgerTimeInput.h"
#include "../video/BurgerTimeVideo.h"
#include "../audio/BurgerTimeAudio.h"
#include <array>
#include <string>
#include <vector>
namespace board_burgertime {
class Emulator {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    bool romLoaded()const{return rom_loaded_;}
    void reset();
    void runFrame();
    void runFrames(u64 n){while(n--)runFrame();}
    BurgerTimeVideo& video(){return video_;} const BurgerTimeVideo& video()const{return video_;}
    BurgerTimeAudio& audio(){return audio_;} const BurgerTimeAudio& audio()const{return audio_;}
    BurgerTimeInput& input(){return input_;} const BurgerTimeInput& input()const{return input_;}
    u64 mainCycles()const{return machine_cycles_;} u64 frameCount()const{return frame_count_;}
    u16 mainPC()const{return main_cpu_.pc();} u16 audioPC()const{return audio_cpu_.pc();}
    u64 mainUnknownOpcodes()const{return main_cpu_.unknownOpcodes();} u64 audioUnknownOpcodes()const{return audio_cpu_.unknownOpcodes();}
private:
    class MainBus:public M6502Bus{public:explicit MainBus(Emulator&e):e_(e){}u8 read(u16 a)override;u8 readOpcode(u16 a)override;void write(u16 a,u8 v)override;void clearDecrypt(){had_written_=false;}private:Emulator&e_;bool had_written_=false;};
    class AudioBus:public M6502Bus{public:explicit AudioBus(Emulator&e):e_(e){}u8 read(u16 a)override;void write(u16 a,u8 v)override;private:Emulator&e_;};
    friend class MainBus;friend class AudioBus;
    MainBus main_bus_; AudioBus audio_bus_; M6502 main_cpu_,audio_cpu_;
    BurgerTimeInput input_; BurgerTimeVideo video_; BurgerTimeAudio audio_;
    std::array<u8,0x800> ram_{}; std::array<u8,16> palette_ram_{}; std::array<u8,0x400> video_ram_{},color_ram_{}; std::array<u8,0x400> audio_ram_{};
    std::array<u8,0x5000> main_rom_{}; std::array<u8,0x1000> audio_rom_{}; std::vector<u8> gfx1_,gfx2_,bg_map_;
    bool rom_loaded_=false,flip_=false,audio_nmi_enable_=false,audio_timer_high_=false,audio_nmi_combined_=false,sound_pending_=false;
    bool prev_coin1_=false,prev_coin2_=false; u8 scroll0_=0,sound_latch_=0;
    u64 machine_cycles_=0,next_frame_cycle_=BurgerTimeTiming::MainCyclesPerFrame,frame_count_=0;
    void advanceMachine(int mainCycles);void updateCoins();void setAudioNmiEnable(bool e);void updateAudioTimerForCycle(u64 c);void updateAudioNmiCombined();bool vblank()const;
};
}

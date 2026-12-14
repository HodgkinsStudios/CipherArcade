#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../cpu/M6801U4.h"
#include "../video/BubbleVideo.h"
#include "../audio/BubbleAudio.h"
#include "../input/BubbleInput.h"
#include "../rom/RomSet.h"
#include <string>
namespace board_bubblebobble {
class Emulator {
public:
    Emulator();
    bool loadRomSet(const std::string& path,std::string& error);
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void runFrame();
    void runFrames(u64 n){while(n--)runFrame();}
    bool romLoaded() const{return rom_loaded_;}
    u64 frameCounter() const{return frame_counter_;}
    Z80& cpu(){return main_cpu_;} const Z80& cpu()const{return main_cpu_;}
    BubbleVideo& video(){return video_;} const BubbleVideo& video()const{return video_;}
    BubbleAudio& audio(){return audio_;} const BubbleAudio& audio()const{return audio_;}
    BubbleInput& input(){return input_;} const BubbleInput& input()const{return input_;}
    Bus& bus(){return main_bus_;} const Bus& bus()const{return main_bus_;}
    Bus& soundBus(){return sound_bus_;} const Bus& soundBus()const{return sound_bus_;}
    const Z80& subCpu()const{return sub_cpu_;}
    Z80& soundCpu(){return sound_cpu_;} const Z80& soundCpu()const{return sound_cpu_;}
    const M6801U4& mcu() const { return mcu_; } M6801U4& mcu() { return mcu_; }
private:
    void coldReset();
    bool installRomSet(const RomSet&,std::string& error);
    static void runBudgetWithDebt(Z80& cpu,int cycles,int& debt);
    static void runMcuBudgetWithDebt(M6801U4& cpu,int cycles,int& debt);
    Z80 main_cpu_,sub_cpu_,sound_cpu_;
    M6801U4 mcu_;
    Bus main_bus_,sub_bus_,sound_bus_;
    BubbleVideo video_;BubbleAudio audio_;BubbleInput input_;RomSet rom_set_;
    bool rom_loaded_;u64 frame_counter_;
    int main_cycle_debt_,sub_cycle_debt_,sound_cycle_debt_,mcu_cycle_debt_;
};
}

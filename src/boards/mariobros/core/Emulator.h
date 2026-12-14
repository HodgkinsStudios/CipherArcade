#pragma once
#include "Types.h"
#include "Timing.h"
#include "Bus.h"
#include "Z80DMA.h"
#include "../cpu/Z80.h"
#include "../video/MarioVideo.h"
#include "../audio/MarioAudio.h"
#include "../input/MarioInput.h"
#include "../rom/RomSet.h"
#include <string>
namespace board_mariobros {
class Emulator : public Z80TimingObserver {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset(); void powerCycle();
    int stepInstruction(); void runFrame(); void runFrames(u64 count);
    void afterCpuBusWrite() override;
    void onCpuTStates(int tstates) override;
    bool romLoaded() const{return rom_loaded_;}
    u64 frameCounter()const{return frame_counter_;} u64 machineCycle()const{return machine_cycle_;}
    Z80& cpu(){return cpu_;} const Z80& cpu()const{return cpu_;}
    Bus& bus(){return bus_;} const Bus& bus()const{return bus_;}
    MarioVideo& video(){return video_;} const MarioVideo& video()const{return video_;}
    MarioAudio& audio(){return audio_;} const MarioAudio& audio()const{return audio_;}
    MarioInput& input(){return input_;} const MarioInput& input()const{return input_;}
    Z80DMA& dma(){return dma_;} const Z80DMA& dma()const{return dma_;}
private:
    int serviceDmaBus();
    void advanceBoard(int cycles); void frameEvent(); void vblankEvent(); void scanlineEvent();
    Z80 cpu_; Bus bus_; Z80DMA dma_; MarioVideo video_; MarioAudio audio_; MarioInput input_; RomSet rom_set_;
    bool rom_loaded_; u64 machine_cycle_,frame_counter_,next_scanline_,next_vblank_,next_frame_;
};
}

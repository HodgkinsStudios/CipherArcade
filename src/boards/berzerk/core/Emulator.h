#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../video/BerzerkVideo.h"
#include "../audio/BerzerkAudio.h"
#include "../input/BerzerkInput.h"
#include <string>
#include <vector>
namespace board_berzerk {
class Emulator : public Z80TimingObserver {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void powerCycle();
    bool loadNvramFile(const std::string& path, std::string& error);
    bool saveNvramFile(const std::string& path, std::string& error) const;
    int stepInstruction();
    void runFrame();
    void runFrames(u64 count);
    void onCpuTStates(int tstates) override;
    bool romLoaded() const {return rom_loaded_;}
    u64 frameCounter() const{return frame_counter_;}
    u64 machineCycle() const{return machine_cycle_;}
    int currentScanline() const{return current_scanline_;}
    Z80& cpu(){return cpu_;} const Z80& cpu()const{return cpu_;}
    Bus& bus(){return bus_;} const Bus& bus()const{return bus_;}
    BerzerkVideo& video(){return video_;} const BerzerkVideo& video()const{return video_;}
    BerzerkAudio& audio(){return audio_;} const BerzerkAudio& audio()const{return audio_;}
    BerzerkInput& input(){return input_;} const BerzerkInput& input()const{return input_;}
private:
    void resetMachine(bool cold);
    void rasterBoundary();
    Z80 cpu_; Bus bus_; BerzerkVideo video_; BerzerkAudio audio_; BerzerkInput input_;
    bool rom_loaded_; u64 machine_cycle_,frame_counter_,next_scanline_cycle_; int current_scanline_;
    std::vector<u8> speech_rom_;
};
}

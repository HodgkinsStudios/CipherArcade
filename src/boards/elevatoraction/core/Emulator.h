// Created by Jacob Hodgkins
#pragma once
#include "Types.h"
#include "TaitoSJBus.h"
#include "../cpu/Z80.h"
#include "../video/TaitoSJVideo.h"
#include "../audio/TaitoSJAudio.h"
#include "../input/ElevatorActionInput.h"
#include "../mcu/TaitoSJMCU.h"
#include "../rom/RomSet.h"
#include <string>
namespace board_elevatoraction {
class Emulator : public Z80TimingObserver {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    int stepInstruction();
    void runFrame();
    void runFrames(u64 n){while(n--)runFrame();}
    void onCpuTStates(int tstates) override;
    bool romLoaded() const{return rom_loaded_;}
    u64 frameCounter() const{return frame_counter_;}
    u64 machineCycle() const{return machine_cycle_;}
    Z80& cpu(){return main_cpu_;} const Z80& cpu()const{return main_cpu_;}
    Z80& soundCpu(){return sound_cpu_;}
    M6805& mcuCpu(){return mcu_.cpu();}
    TaitoSJVideo& video(){return video_;} const TaitoSJVideo& video()const{return video_;}
    TaitoSJAudio& audio(){return audio_;} const TaitoSJAudio& audio()const{return audio_;}
    ElevatorActionInput& input(){return input_;} const ElevatorActionInput& input()const{return input_;}
    RomSet& romSet(){return rom_set_;}
    const TaitoSJBus& mainBus()const{return main_bus_;}
private:
    class SoundClockObserver : public Z80TimingObserver {
    public:
        SoundClockObserver():owner_(0){}
        void setOwner(Emulator* owner){owner_=owner;}
        void onCpuTStates(int tstates) override;
    private:
        Emulator* owner_;
    };
    void onSoundCpuTStates(int tstates);
    void advanceBoard(int cycles);
    void runSecondaryProcessors();
    void dispatchEvents();
    void renderVblank();
    void syncWatchdogKick();
    void servicePendingReset();
    void softResetFromWatchdog();
    bool rom_loaded_;RomSet rom_set_;ElevatorActionInput input_;TaitoSJVideo video_;TaitoSJAudio audio_;TaitoSJMCU mcu_;TaitoSJBus main_bus_;TaitoSJSoundBus sound_bus_;Z80 main_cpu_,sound_cpu_;SoundClockObserver sound_clock_observer_;
    u64 machine_cycle_,frame_counter_,next_vblank_,next_frame_,next_sound_irq_;u64 last_watchdog_;unsigned watchdog_age_;bool watchdog_reset_pending_;
};
}

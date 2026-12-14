#pragma once
#include "Types.h"
#include "Bus.h"
#include "../cpu/Z80.h"
#include "../cpu/Z8002.h"
#include "../video/PolePositionVideo.h"
#include "../audio/PolePositionAudio.h"
#include "../input/PolePositionInput.h"
#include "../rom/PolePositionROM.h"
#include "../custom/Namco51xx.h"
#include "../custom/Namco52xx.h"
#include "../custom/Namco53xx.h"
#include "../custom/Namco54xx.h"
#include <string>

namespace board_polepositionii {
class Emulator : public Z80TimingObserver {
public:
    Emulator();
    ~Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    int stepInstruction();
    void runFrame();
    void runFrames(u64 count);
    void onCpuTStates(int tstates) override;

    bool romLoaded() const { return rom_loaded_; }
    u64 frameCounter() const { return frame_counter_; }
    u64 watchdogResetCount() const { return watchdog_reset_count_; }
    u64 machineCycle() const { return machine_cycle_; }
    int currentScanline() const { return current_scanline_; }

    Z80& cpu(){return z80_;} const Z80& cpu() const{return z80_;}
    Z8002& subCpu(int n){return z8002_[n&1];} const Z8002& subCpu(int n) const{return z8002_[n&1];}
    PolePositionBus& bus(){return bus_;} const PolePositionBus& bus()const{return bus_;}
    PolePositionVideo& video(){return video_;} const PolePositionVideo& video()const{return video_;}
    PolePositionAudio& audio(){return audio_;} const PolePositionAudio& audio()const{return audio_;}
    PolePositionInput& input(){return input_;} const PolePositionInput& input()const{return input_;}
    const Namco51xx& namco51xx() const { return namco51_; }
    const Namco52xx& namco52xx() const { return namco52_; }
    const Namco53xx& namco53xx() const { return namco53_; }
    const Namco54xx& namco54xx() const { return namco54_; }
private:
    static std::string nvramPath();
    void loadNvram();
    void saveNvram() const;
    void scanlineEvent(int scanline);
    void runSubCpus(int mainCycles);
    void runCustomMcus(int mainCycles);
    Z80 z80_;
    Z8002 z8002_[2];
    PolePositionBus bus_;
    PolePositionVideo video_;
    PolePositionAudio audio_;
    PolePositionInput input_;
    Namco51xx namco51_;
    Namco52xx namco52_;
    Namco53xx namco53_;
    Namco54xx namco54_;
    PolePositionROM rom_;
    bool rom_loaded_;
    u64 machine_cycle_;
    u64 frame_counter_;
    int current_scanline_;
    u64 next_scanline_cycle_;
    long long sub_credit_[2];
    bool sub_was_running_[2];
    long long mcu_credit_[4];
    u8 last_io06_control_;
    u64 io06_cycles_to_edge_;
    bool io06_read_stretch_;
    bool io06_timer_state_;
    bool watchdog_reset_pending_;
    u64 watchdog_reset_count_;
};
}

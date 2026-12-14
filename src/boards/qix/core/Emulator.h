#pragma once
#include "Types.h"
#include "Timing.h"
#include "../cpu/M6809.h"
#include "../video/QixVideo.h"
#include "../audio/QixAudio.h"
#include "../input/QixInput.h"
#include "../machine/PIA6821.h"
#include "../rom/RomSet.h"
#include <array>
#include <string>

namespace board_qix {

class Emulator {
public:
    Emulator();

    bool loadEmbeddedRomSet(std::string& error);
    bool loadNvramFile(const std::string& path, std::string& error);
    bool saveNvramFile(const std::string& path, std::string& error) const;

    void reset();
    void powerCycle() { reset(); }
    void runFrame();
    void runFrames(u64 n) { while (n--) runFrame(); }

    bool romLoaded() const { return rom_loaded_; }
    u64 frameCounter() const { return frame_; }
    QixVideo& video() { return video_; }
    const QixVideo& video() const { return video_; }
    QixAudio& audio() { return audio_; }
    const QixAudio& audio() const { return audio_; }
    QixInput& input() { return input_; }
    const QixInput& input() const { return input_; }
    M6809& mainCpu() { return maincpu_; }
    M6809& videoCpu() { return videocpu_; }
    bool coinLockout() const { return coin_lockout_; }
    u64 coinCounter() const { return coin_counter_; }

private:
    M6809 maincpu_, videocpu_;
    QixVideo video_;
    QixAudio audio_;
    QixInput input_;
    PIA6821 pia0_, pia1_, pia2_, sndpia0_;
    RomSet roms_;
    std::array<u8, 0x400> shared_, mainram_, nvram_;
    std::array<u8, 65536> vram_;
    u8 vaddr_hi_, vaddr_lo_;
    int scanline_;
    u8 scanline_latch_;
    bool rom_loaded_;
    u64 frame_;
    u64 audio_cycle_rem_;
    int main_cycle_credit_, video_cycle_credit_, audio_cycle_credit_;
    bool coin_lockout_, coin_counter_line_;
    u64 coin_counter_;

    u8 mainRead(u16 address);
    void mainWrite(u16 address, u8 value);
    u8 videoRead(u16 address);
    void videoWrite(u16 address, u8 value);
    void configurePIAs();
};

} // namespace board_qix

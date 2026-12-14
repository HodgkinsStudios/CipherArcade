#pragma once
#include "Types.h"
#include "Timing.h"
#include "../cpu/M6809.h"
#include "../cpu/HD63701.h"
#include "../video/PaclandVideo.h"
#include "../audio/PaclandAudio.h"
#include "../input/PaclandInput.h"
#include "../rom/EmbeddedPaclandROM.h"
#include <array>
#include <string>
#include <cstddef>

namespace board_pacland {

class Emulator : public M6809Bus, public HD63701Bus {
public:
    Emulator();
    bool loadEmbeddedRomSet(std::string& error);
    void reset();
    void runFrame();
    void runFrames(u64 n){while(n--)runFrame();}
    bool romLoaded() const{return loaded_;}
    u64 frameCounter() const{return frames_;}
    u16 mainPC() const{return maincpu_.pc();}
    u16 mcuPC() const{return mcu_.pc();}
    u16 mcuX() const{return mcu_.x();} u16 mcuSP() const{return mcu_.sp();}
    u8 mcuA() const{return mcu_.a();} u8 mcuB() const{return mcu_.b();} u8 mcuCC() const{return mcu_.cc();}
    bool coinLockout() const{return coin_lockout_;}
    u64 coinCounter(unsigned i) const{return coin_counter_[i&1];}
    bool led(unsigned i) const{return led_[i&1];}
    u64 watchdogServiceCount() const{return watchdog_services_;}
    u64 watchdogResetCount() const{return watchdog_resets_;}
    u64 mainIllegalCount() const{return maincpu_.illegalCount();}
    u64 mcuTrapCount() const{return mcu_.trapCount();}
    u8 mcuDebugRead(u16 a){return mcu_.debugRead(a);}
    std::size_t fgNonZero() const;
    std::size_t bgNonZero() const;
    std::size_t spriteNonZero() const;

    PaclandVideo& video(){return video_;} const PaclandVideo& video()const{return video_;}
    PaclandAudio& audio(){return audio_;} const PaclandAudio& audio()const{return audio_;}
    PaclandInput& input(){return input_;} const PaclandInput& input()const{return input_;}

    u8 read6809(u16 a) override; void write6809(u16 a,u8 v) override;
    u8 read63701(u16 a) override; void write63701(u16 a,u8 v) override;
    u8 read63701Port1() override{return input_.in2();}
    u8 read63701Port2() override{return 0xff;}
    void write63701Port1(u8 v) override{applyPort1Output(v);}
    void write63701Port2(u8 v) override{applyPort2Output(v);}

private:
    void coldReset();
    void watchdogReset();
    void applyPort1Output(u8 v);
    void applyPort2Output(u8 v);
    M6809 maincpu_; HD63701 mcu_;
    PaclandVideo video_; PaclandAudio audio_; PaclandInput input_; PaclandROMData rom_;
    std::array<u8,0x1000> fg_ram_,bg_ram_;
    std::array<u8,0x1800> sprite_ram_;
    std::array<u8,0x800> mcu_ram_;
    bool loaded_,main_irq_enable_,mcu_irq_enable_;
    u8 bank_,mcu_p1_out_,mcu_p2_out_;
    bool coin_lockout_;
    std::array<bool,2> led_;
    std::array<bool,2> coin_counter_level_;
    std::array<u64,2> coin_counter_;
    int main_debt_,mcu_debt_;
    unsigned watchdog_frames_;
    u64 watchdog_services_;
    u64 watchdog_resets_;
    u64 frames_;
};

} // namespace board_pacland

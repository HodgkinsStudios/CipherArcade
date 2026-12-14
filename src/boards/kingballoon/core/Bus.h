#pragma once
#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>
namespace board_kingballoon {
class KingBallVideo; class KingBallAudio; class KingBallInput; class KingBallSoundBus; class Z80;
class Bus:public Z80Bus{
public:
    Bus();
    void connect(KingBallVideo* video,KingBallAudio* audio,KingBallInput* input,KingBallSoundBus* sound,Z80* cpu);
    bool installProgramROM(const std::vector<u8>& rom);
    void powerOnReset(); void reset();
    u8 read8(u16 a) override; void write8(u16 a,u8 v) override; u8 ioRead(u16 p) override; void ioWrite(u16 p,u8 v) override;
    const std::array<u8,0x400>& videoRam()const{return vram_;}
    const std::array<u8,0x100>& objectRam()const{return objram_;}
    bool irqEnabled()const{return irq_enable_;}
    u64 watchdogReads()const{return watchdog_reads_;}
    u64 coinCounterPulses()const{return coin_counter_pulses_;}
private:
    u8 mappedRead(u16 a) const;
    std::array<u8,0x4000> rom_; std::array<u8,0x400> ram_,vram_; std::array<u8,0x100> objram_;
    KingBallVideo* video_;KingBallAudio* audio_;KingBallInput* input_;KingBallSoundBus* sound_;Z80* cpu_;
    bool irq_enable_,coin_counter_line_;u8 speech_mux_,speech_cmd_;u64 watchdog_reads_,coin_counter_pulses_;
};
}

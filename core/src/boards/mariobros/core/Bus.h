#pragma once
#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>
#include <string>
namespace board_mariobros {
class MarioVideo; class MarioAudio; class MarioInput; class Z80; class Z80DMA;
class Bus : public Z80Bus {
public:
    Bus();
    void connect(MarioVideo* video,MarioAudio* audio,MarioInput* input,Z80DMA* dma,Z80* cpu);
    void powerOnReset(); void reset();
    bool installProgramROM(const std::vector<u8>& rom);
    bool loadNvram(const std::string& path);
    bool saveNvram(const std::string& path) const;
    u8 read8(u16 address) override; void write8(u16 address,u8 value) override;
    u8 ioRead(u16 port) override; void ioWrite(u16 port,u8 value) override;
    u8 interruptAcknowledge(u8 requestedVector) override { return requestedVector; }
    u8 dmaRead(u16 address) { return readDecoded(address); }
    void dmaWrite(u16 address,u8 value) { writeDecoded(address,value); }
    bool nmiMask() const { return nmi_mask_; }
    const std::array<u8,0x400>& videoRAM() const { return video_ram_; }
    const std::array<u8,0x400>& spriteRAM() const { return sprite_ram_; }
    const std::array<u8,8>& outputLatch() const { return output_latch_; }
    u64 coin1Pulses() const { return coin1_pulses_; } u64 coin2Pulses() const { return coin2_pulses_; }
private:
    u8 readDecoded(u16 a) const; void writeDecoded(u16 a,u8 v);
    MarioVideo* video_; MarioAudio* audio_; MarioInput* input_; Z80DMA* dma_; Z80* cpu_;
    std::array<u8,0x10000> rom_;
    std::array<u8,0x800> ram_;
    std::array<u8,0x800> nvram_;
    std::array<u8,0x400> sprite_ram_;
    std::array<u8,0x400> video_ram_;
    std::array<u8,8> output_latch_;
    bool nmi_mask_; u64 coin1_pulses_,coin2_pulses_;
};
}

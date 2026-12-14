#pragma once
#include "../cpu/Z80Bus.h"
#include "Types.h"
#include <array>
#include <functional>
#include <cstddef>
#include <vector>
namespace board_tapper {
class TapperInput; class McrVideo; class SsioBus; class Z80; class Z80CTC;
class McrBus : public Z80Bus {
public:
    McrBus();
    void connect(TapperInput*,McrVideo*,SsioBus*,Z80*,Z80CTC*,const std::function<void()>& soundSync);
    bool installROM(const std::vector<u8>& r);
    void reset(bool cold);
    bool loadNvram(const u8* data, std::size_t size);
    const std::array<u8,0x800>& nvram() const{return nvram_;}
    void clearNvram(){nvram_.fill(0xff);}
    u8 read8(u16 a) override; void write8(u16 a,u8 v) override;
    u8 ioRead(u16 p) override; void ioWrite(u16 p,u8 v) override;
    u8 interruptAcknowledge(u8) override; void interruptRetired() override;
    const std::array<u8,0x800>& videoRam()const{return vram_;}
    const std::array<u8,0x200>& spriteRam()const{return sram_;}
    bool cocktailFlip()const{return cocktailFlip_;}
    u64 watchdogWrites()const{return watchdogWrites_;}
private:
    TapperInput* input_;McrVideo* video_;SsioBus* ssio_;Z80* cpu_;Z80CTC* ctc_;
    std::array<u8,0xe000> rom_{}; std::array<u8,0x800> nvram_{};std::array<u8,0x200>sram_{};std::array<u8,0x800>vram_{};
    bool cocktailFlip_;u64 watchdogWrites_;std::function<void()> soundSync_;
    void updateIrq();
};
}

#pragma once
#include "Types.h"
#include "../cpu/Z80Bus.h"
#include <array>
#include <vector>
namespace board_kungfumaster {
class M62Video; class IremM62Audio; class M62Input; class Z80;
class Bus:public Z80Bus {
public:
    Bus();
    void connect(M62Video* v,IremM62Audio* a,M62Input* i,Z80* cpu);
    bool installProgramROM(const std::vector<u8>& rom);
    void powerOnReset(); void reset();
    u8 read8(u16 a) override; void write8(u16 a,u8 v) override;
    u8 ioRead(u16 p) override; void ioWrite(u16 p,u8 v) override;
    u8 interruptAcknowledge(u8 requestedVector) override;
    const std::array<u8,0x1000>& tileRam()const{return tile_ram_;}
    const std::array<u8,0x100>& spriteRam()const{return sprite_ram_;}
    const std::array<u8,0x1000>& workRam()const{return work_ram_;}
    u16 hscroll()const{return hscroll_;}
private:
    std::array<u8,0x8000> rom_; std::array<u8,0x100> sprite_ram_; std::array<u8,0x1000> tile_ram_,work_ram_;
    M62Video* video_;IremM62Audio* audio_;M62Input* input_;Z80* cpu_;u16 hscroll_;
};
}

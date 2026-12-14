#pragma once
#include "Types.h"
#include "../cpu/Z80Bus.h"
namespace board_galaga {
class Emulator;
class Bus : public Z80Bus {
public:
    Bus(Emulator& owner, int cpuIndex): owner_(owner), cpu_index_(cpuIndex) {}
    u8 read8(u16 address) override;
    void write8(u16 address,u8 value) override;
    u8 ioRead(u16) override { return 0xff; }
    void ioWrite(u16,u8) override {}
private:
    Emulator& owner_; int cpu_index_;
};
}

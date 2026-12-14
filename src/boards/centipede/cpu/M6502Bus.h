// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
namespace board_centipede {
class M6502Bus {
public:
    virtual ~M6502Bus() {}
    virtual u8 cpuRead(u16 address) = 0;
    virtual void cpuWrite(u16 address, u8 value) = 0;
    virtual int takeWaitCycles() = 0;
};
}

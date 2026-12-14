#pragma once
#include "../core/Types.h"

namespace board_donkeykong {
class MCS48Bus {
public:
    virtual ~MCS48Bus() {}
    virtual u8 programRead(u16 address) = 0;
    virtual u8 externalRead(u8 address) = 0;
    virtual void externalWrite(u8 address, u8 value) = 0;
    virtual u8 busRead() = 0;
    virtual void busWrite(u8 value) = 0;
    virtual u8 portRead(int port, u8 latch) = 0;
    virtual void portWrite(int port, u8 value) = 0;
    virtual bool testRead(int test) = 0;
};
} // namespace board_donkeykong

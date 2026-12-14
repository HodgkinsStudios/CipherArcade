#pragma once
#include "../core/Types.h"
namespace invemu {
class Intel8080Bus {
public:
    virtual ~Intel8080Bus() {}
    virtual u8 readMemory(u16 address)=0;
    virtual void writeMemory(u16 address,u8 value)=0;
    virtual u8 readPort(u8 port)=0;
    virtual void writePort(u8 port,u8 value)=0;
};
}

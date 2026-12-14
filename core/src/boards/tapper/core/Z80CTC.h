#pragma once
#include "Types.h"
#include <array>
namespace board_tapper {
class Z80CTC {
public:
    Z80CTC();
    void reset();
    void tick(int cpuTStates);
    void trigger(int channel, bool state);
    u8 read(int channel) const;
    void write(int channel, u8 data);
    bool irqLine() const;
    u8 acknowledge();
    void reti();
private:
    struct Ch { u16 mode=0x02; u16 tconst=0x100; u16 down=0x100; bool ext=false; bool pending=false; bool inService=false; int prescaleAccum=0; };
    std::array<Ch,4> c_;
    u8 vector_;
    void expire(int ch);
    bool activeEdge(const Ch& c,bool state) const;
    bool blockedByHigherService(int ch) const;
};
}

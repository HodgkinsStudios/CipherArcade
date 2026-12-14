#pragma once

#include "../core/Types.h"

namespace board_dokidokipenguinland {

// Minimal electrical interface seen by the Z80 core.  Keeping this separate
// from a concrete board bus makes the CPU independently testable with
// flat 64 KiB exerciser memories while the arcade board retains its mirrors,
// latches and side effects.
class Z80Bus {
public:
    virtual ~Z80Bus() {}
    virtual u8 read8(u16 address) = 0;
    virtual void write8(u16 address, u8 value) = 0;
    virtual u8 ioRead(u16 port) = 0;
    virtual void ioWrite(u16 port, u8 value) = 0;

    // Called during the maskable interrupt acknowledge M1 cycle. Most generic
    // test buses can simply return the vector previously supplied to requestIrq(),
    // while a machine may override this so the CPU samples the *current* interrupt-bus
    // controller latch at acknowledge time, matching the physical board.
    virtual u8 interruptAcknowledge(u8 requestedVector) { return requestedVector; }
};

} // namespace board_dokidokipenguinland

#pragma once

#include "../core/Types.h"

namespace board_flicky {

// Minimal electrical interface seen by the Z80 core.  Keeping this separate
// from a concrete arcade board bus makes the CPU independently testable with
// flat 64 KiB exerciser memories while the arcade board retains its mirrors,
// latches and side effects.
class Z80Bus {
public:
    virtual ~Z80Bus() {}
    virtual u8 read8(u16 address) = 0;
    // Separate M1 fetch path is required by Sega encrypted Z80s (315-5051).
    virtual u8 readOpcode(u16 address) { return read8(address); }
    // Sega System 1 clocks M1 at /6 while other CPU cycles use /5.
    virtual int opcodeFetchExtraTStates() { return 0; }

    // Board/device wait-state hooks. globalWaitExtraTStates() models a WAIT
    // line that can stall any Z80 bus cycle (for example System 1's PSG READY
    // merger on the sound CPU). memoryAccessExtraTStates() models address-
    // specific contention such as Sega System 1 VRAM/FIXST arbitration.
    // cpuTotalCycles is the CPU time at the nominal end of the bus cycle,
    // before these additional waits are inserted.
    virtual int globalWaitExtraTStates(u64 cpuTotalCycles) { (void)cpuTotalCycles; return 0; }
    virtual int memoryAccessExtraTStates(u16 address, bool write, u64 cpuTotalCycles) {
        (void)address; (void)write; (void)cpuTotalCycles; return 0;
    }
    virtual void write8(u16 address, u8 value) = 0;
    virtual u8 ioRead(u16 port) = 0;
    virtual void ioWrite(u16 port, u8 value) = 0;

    // Called during the maskable interrupt acknowledge M1 cycle. Most generic
    // test buses can simply return the vector previously supplied to requestIrq(),
    // while boards may override this so the CPU samples the *current* sync-bus
    // controller latch at acknowledge time, matching the physical board.
    virtual u8 interruptAcknowledge(u8 requestedVector) { return requestedVector; }
};

} // namespace board_flicky

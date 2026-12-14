#pragma once
#include "../core/Types.h"
#include "MCS48Bus.h"
#include <array>

namespace board_donkeykong {

// Intel MCS-48 / 8035-compatible core used by Donkey Kong's MB8884 sound MCU.
// The DK sound board uses the 64-byte RAM, external-program-memory variant.
class MCS48 {
public:
    MCS48();
    void connectBus(MCS48Bus* bus) { bus_ = bus; }
    void reset();
    void powerOnReset();
    int step();
    int runCycles(int cycles);
    void setIrqLine(bool asserted) { irq_line_ = asserted; }

    u16 pc() const { return pc_; }
    u8 accumulator() const { return a_; }
    u8 psw() const { return psw_; }
    u8 p1Latch() const { return p1_; }
    u8 p2Latch() const { return p2_; }
    u64 totalCycles() const { return total_cycles_; }
    const std::array<u64,256>& opcodeCounts() const { return opcode_counts_; }
    u64 externalInterrupts() const { return external_interrupts_; }
    u64 timerInterrupts() const { return timer_interrupts_; }

private:
    enum { C_FLAG=0x80, A_FLAG=0x40, F0_FLAG=0x20, B_FLAG=0x10 };
    enum TimeMode { TIME_STOPPED=0, TIMER_ENABLED=1, COUNTER_ENABLED=2 };

    u8 fetch();
    u8 argument();
    u8& reg(int n);
    u8 ramRead(u8 address) const { return ram_[address & 0x3f]; }
    void ramWrite(u8 address, u8 value) { ram_[address & 0x3f] = value; }
    void add(u8 value, bool withCarry);
    void jumpPage(bool condition);
    void absoluteJump(unsigned page, bool call);
    void pushPcPsw();
    void pullPc(bool restorePsw);
    int serviceInterruptIfNeeded();
    void burn(int cycles);
    void timerTick(int cycles);
    void expanderRead(int port);
    void expanderWrite(int port, bool useAnd, bool useOr);
    u8 readP1();
    u8 readP2();
    void writeP1(u8 value);
    void writeP2(u8 value);

    MCS48Bus* bus_;
    std::array<u8,64> ram_;
    u16 pc_;
    u16 a11_;
    u8 a_;
    u8 psw_;
    bool f1_;
    u8 p1_;
    u8 p2_;
    u8 bus_latch_;
    u8 timer_;
    unsigned prescaler_;
    bool timer_flag_;
    bool timer_overflow_;
    bool timer_irq_enabled_;
    bool external_irq_enabled_;
    bool irq_line_;
    bool irq_in_progress_;
    int time_mode_;
    bool t1_history_;
    std::array<u8,4> expander_;
    u64 total_cycles_;
    std::array<u64,256> opcode_counts_;
    u64 external_interrupts_;
    u64 timer_interrupts_;
};

} // namespace board_donkeykong

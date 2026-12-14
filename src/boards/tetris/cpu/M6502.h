#pragma once

#include "../core/Types.h"

namespace board_tetris {

class M6502Bus {
public:
    virtual ~M6502Bus() {}
    virtual u8 read(u16 address) = 0;
    virtual void write(u16 address, u8 value) = 0;
};

class M6502 {
public:
    typedef void (*CycleCallback)(void* user);

    explicit M6502(M6502Bus& bus);

    void reset();
    int step();
    void setIRQ(bool asserted) { irq_line_ = asserted; }
    bool irqLine() const { return irq_line_; }
    bool halted() const { return halted_; }
    void setCycleCallback(CycleCallback cb, void* user) { cycle_callback_ = cb; cycle_user_ = user; }

    u16 pc() const { return pc_; }
    u8 a() const { return a_; }
    u8 x() const { return x_; }
    u8 y() const { return y_; }
    u8 sp() const { return sp_; }
    u8 p() const { return p_; }
    u64 totalCycles() const { return total_cycles_; }
    u64 genericDummyCycles() const { return generic_dummy_cycles_; }
    u64 cycleOverruns() const { return cycle_overruns_; }

private:
    enum Flag {
        C = 0x01, Z = 0x02, I = 0x04, D = 0x08,
        B = 0x10, U = 0x20, V = 0x40, N = 0x80
    };

    void accountBusCycle();
    u8 rd(u16 address);
    void wr(u16 address, u8 value);
    void dummyRead(u16 address) { (void)rd(address); }
    u8 fetch8() { return rd(pc_++); }
    u16 fetch16();
    u16 read16(u16 address);
    u16 read16Bug(u16 address);

    void push(u8 v) { wr(static_cast<u16>(0x0100 | sp_), v); --sp_; }
    u8 pop() { ++sp_; return rd(static_cast<u16>(0x0100 | sp_)); }
    void push16(u16 v) { push(static_cast<u8>(v >> 8)); push(static_cast<u8>(v)); }
    u16 pop16() { const u8 lo = pop(); const u8 hi = pop(); return static_cast<u16>(lo | (hi << 8)); }

    void setFlag(Flag f, bool on) { if (on) p_ |= f; else p_ &= static_cast<u8>(~f); }
    bool flag(Flag f) const { return (p_ & f) != 0; }
    void setNZ(u8 v) { setFlag(Z, v == 0); setFlag(N, (v & 0x80) != 0); }

    u16 zp();
    u16 zpx();
    u16 zpy();
    u16 abs();
    u16 abxRead(bool& cross);
    u16 abyRead(bool& cross);
    u16 abxWrite();
    u16 abyWrite();
    u16 izx();
    u16 izyRead(bool& cross);
    u16 izyWrite();
    int branch(bool condition);

    void opADC(u8 value);
    void opSBC(u8 value);
    void opCMP(u8 reg, u8 value);
    u8 opASL(u8 v);
    u8 opLSR(u8 v);
    u8 opROL(u8 v);
    u8 opROR(u8 v);
    int serviceIRQ();
    int illegalNOP(u8 opcode);

    M6502Bus& bus_;
    u16 pc_;
    u8 a_, x_, y_, sp_, p_;
    bool irq_line_;
    bool halted_;
    u64 total_cycles_;
    u64 generic_dummy_cycles_;
    u64 cycle_overruns_;
    int bus_cycles_this_step_;
    bool suppress_cycle_callback_;
    CycleCallback cycle_callback_;
    void* cycle_user_;
};

} // namespace board_tetris

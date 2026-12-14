// Created by Jacob Hodgkins
#pragma once

#include "../core/Types.h"

namespace board_millipede {
class Bus;

class M6502 {
public:
    M6502();
    void attach(Bus* bus) { bus_ = bus; }
    void reset();
    int step();
    void setIrqLine(bool level) { irq_line_ = level; }

    u16 pc() const { return pc_; }
    u8 a() const { return a_; }
    u8 x() const { return x_; }
    u8 y() const { return y_; }
    u8 sp() const { return sp_; }
    u8 p() const { return p_; }
    u64 totalCycles() const { return total_cycles_; }
    u64 unimplementedOpcodeCount() const { return unimplemented_opcodes_; }

private:
    enum Flag {
        C = 0x01, Z = 0x02, I = 0x04, D = 0x08,
        B = 0x10, U = 0x20, V = 0x40, N = 0x80
    };

    u8 rd(u16 a);
    void wr(u16 a, u8 v);
    u16 rd16(u16 a);
    u16 rd16bug(u16 a);
    u8 fetch8();
    u16 fetch16();
    void push(u8 v);
    u8 pull();
    void setNZ(u8 v);
    bool flag(Flag f) const { return (p_ & f) != 0; }
    void setFlag(Flag f, bool on) { if (on) p_ |= f; else p_ &= ~static_cast<u8>(f); }

    u16 zp();
    u16 zpx();
    u16 zpy();
    u16 abs();
    u16 absx(bool& cross);
    u16 absy(bool& cross);
    u16 indx();
    u16 indy(bool& cross);

    void adc(u8 v);
    void sbc(u8 v);
    void cmp(u8 r, u8 v);
    u8 asl(u8 v);
    u8 lsr(u8 v);
    u8 rol(u8 v);
    u8 ror(u8 v);
    int branch(bool take);
    int serviceInterrupt(u16 vector, bool brk);

    Bus* bus_;
    u16 pc_;
    u8 a_, x_, y_, sp_, p_;
    bool irq_line_;
    u64 total_cycles_;
    u64 unimplemented_opcodes_;
};

} // namespace board_millipede

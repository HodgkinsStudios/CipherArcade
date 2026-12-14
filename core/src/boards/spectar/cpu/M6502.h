#pragma once

#include "../core/Types.h"

namespace board_spectar {

class M6502Bus {
public:
    virtual ~M6502Bus() {}
    virtual u8 read(u16 address) = 0;
    virtual void write(u16 address, u8 value) = 0;
};

class M6502 {
public:
    M6502();

    void connectBus(M6502Bus* bus) { bus_ = bus; }
    void reset();
    void setIRQ(bool level) { irq_line_ = level; }
    bool irqLine() const { return irq_line_; }

    int step();

    u16 pc() const { return pc_; }
    u8 a() const { return a_; }
    u8 x() const { return x_; }
    u8 y() const { return y_; }
    u8 sp() const { return sp_; }
    u8 p() const { return static_cast<u8>(p_ | U); }
    u64 totalCycles() const { return total_cycles_; }
    u8 lastOpcode() const { return last_opcode_; }
    bool jammed() const { return jammed_; }

private:
    enum Flag : u8 { C=0x01, Z=0x02, I=0x04, D=0x08, B=0x10, U=0x20, V=0x40, N=0x80 };

    u8 rd(u16 a) { return bus_->read(a); }
    void wr(u16 a, u8 v) { bus_->write(a, v); }
    u8 fetch8() { return rd(pc_++); }
    u16 fetch16();
    u16 read16(u16 a);
    u16 read16Bug(u16 a);

    void push(u8 v) { wr(static_cast<u16>(0x0100 | sp_), v); --sp_; }
    u8 pull() { ++sp_; return rd(static_cast<u16>(0x0100 | sp_)); }

    bool flag(Flag f) const { return (p_ & f) != 0; }
    void setFlag(Flag f, bool on) { if (on) p_ |= f; else p_ &= static_cast<u8>(~f); }
    void setZN(u8 v) { setFlag(Z, v == 0); setFlag(N, (v & 0x80) != 0); }

    u16 zp() { return fetch8(); }
    u16 zpx() { return static_cast<u8>(fetch8() + x_); }
    u16 zpy() { return static_cast<u8>(fetch8() + y_); }
    u16 abs() { return fetch16(); }
    u16 absx(bool& cross);
    u16 absy(bool& cross);
    u16 indx();
    u16 indy(bool& cross);

    void opORA(u8 v) { a_ |= v; setZN(a_); }
    void opAND(u8 v) { a_ &= v; setZN(a_); }
    void opEOR(u8 v) { a_ ^= v; setZN(a_); }
    void opADC(u8 v);
    void opSBC(u8 v);
    void opCMP(u8 r, u8 v);
    u8 opASL(u8 v);
    u8 opLSR(u8 v);
    u8 opROL(u8 v);
    u8 opROR(u8 v);
    u8 opINC(u8 v) { v = static_cast<u8>(v + 1); setZN(v); return v; }
    u8 opDEC(u8 v) { v = static_cast<u8>(v - 1); setZN(v); return v; }

    int branch(bool cond);
    int serviceIRQ();
    int illegalNOP(u8 opcode);

    M6502Bus* bus_;
    u16 pc_;
    u8 a_, x_, y_, sp_, p_;
    bool irq_line_;
    bool irq_inhibit_one_;
    bool jammed_;
    u8 last_opcode_;
    u64 total_cycles_;
};

} // namespace board_spectar

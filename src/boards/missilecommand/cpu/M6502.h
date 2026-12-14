#pragma once
#include "../core/Types.h"

namespace board_missilecommand {

class M6502Bus {
public:
    virtual ~M6502Bus() {}
    virtual u8 read6502(u16 address, bool opcodeFetch) = 0;
    virtual void write6502(u16 address, u8 value) = 0;
    virtual void tick6502Cycle() = 0;
    virtual bool irqLine() const = 0;
    virtual int consumeWaitStates() = 0;
};

class M6502 {
public:
    M6502();
    void connectBus(M6502Bus* bus) { bus_ = bus; }
    void reset();
    int step();

    u16 pc() const { return pc_; }
    u8 a() const { return a_; }
    u8 x() const { return x_; }
    u8 y() const { return y_; }
    u8 s() const { return s_; }
    u8 p() const { return p_; }
    u64 totalCycles() const { return cycles_; }

private:
    enum Flag { C=0x01, Z=0x02, I=0x04, D=0x08, B=0x10, U=0x20, V=0x40, N=0x80 };
    M6502Bus* bus_;
    u16 pc_;
    u8 a_, x_, y_, s_, p_;
    u64 cycles_;
    // I-flag value that was present at the opcode prefetch/SYNC sampling point.
    // CLI/SEI/PLP update I after that prefetch on a real NMOS 6502.
    bool irq_sample_i_;

    u8 rd(u16 a, bool sync=false);
    void wr(u16 a, u8 v);
    void idle(u16 a);
    u8 fetch();
    u16 fetch16();
    void push(u8 v);
    u8 pull();
    void setNZ(u8 v);
    bool flag(Flag f) const { return (p_ & f) != 0; }
    void setFlag(Flag f, bool on) { if (on) p_ |= f; else p_ &= static_cast<u8>(~f); }
    void adc(u8 v);
    void sbc(u8 v);
    void compare(u8 r, u8 v);
    void branch(bool cond);
    void interrupt(u16 vector, bool brk);

    u16 zp();
    u16 zpx(bool write=false);
    u16 zpy(bool write=false);
    u16 abs();
    u16 absx(bool write=false);
    u16 absy(bool write=false);
    u16 indx();
    u16 indy(bool write=false);

    template<typename F> void rmw(u16 a, F fn) {
        u8 v = rd(a);
        wr(a, v); // NMOS 6502 dummy write of old value
        v = fn(v);
        wr(a, v);
    }
};

} // namespace board_missilecommand

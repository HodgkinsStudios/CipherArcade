// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <cstddef>

namespace board_superpacman {

class M6809Bus {
public:
    virtual ~M6809Bus() {}
    virtual u8 cpuRead(bool subCpu, u16 address) = 0;
    virtual void cpuWrite(bool subCpu, u16 address, u8 value) = 0;
};

struct M6809State {
    u16 pc, s, u, x, y;
    u8 a, b, dp, cc;
    u64 cycles;
    bool irqLine;
    bool resetLine;
    bool syncWaiting;
    bool cwaiWaiting;
    u64 instructions;
    u64 illegalOpcodes;
};

class M6809 {
public:
    explicit M6809(bool subCpu=false);
    void connect(M6809Bus* bus) { bus_ = bus; }
    void reset();
    void setResetLine(bool asserted);
    void setIRQ(bool asserted) { irq_line_ = asserted; }
    bool irq() const { return irq_line_; }
    int step();
    int runCycles(int budget);
    u64 totalCycles() const { return cycles_; }
    u64 instructionCount() const { return instructions_; }
    u64 illegalOpcodeCount() const { return illegal_opcodes_; }
    u16 pc() const { return pc_; }
    M6809State captureState() const;
    void restoreState(const M6809State& st);

private:
    enum : u8 { C=0x01, V=0x02, Z=0x04, N=0x08, I=0x10, H=0x20, F=0x40, E=0x80 };
    M6809Bus* bus_;
    bool sub_;
    u16 pc_, s_, u_, x_, y_;
    u8 a_, b_, dp_, cc_;
    bool irq_line_, reset_line_, sync_waiting_, cwai_waiting_;
    u64 cycles_, instructions_, illegal_opcodes_;

    u8 rd(u16 a); void wr(u16 a,u8 v);
    u8 f8(); u16 f16();
    u16 r16(u16 a); void w16(u16 a,u16 v);
    void push8(u16& sp,u8 v); void push16(u16& sp,u16 v);
    u8 pull8(u16& sp); u16 pull16(u16& sp);
    u16 D() const { return (u16(a_)<<8)|b_; }
    void setD(u16 v) { a_=u8(v>>8); b_=u8(v); }

    void setNZ8(u8 v); void setNZ16(u16 v);
    u8 add8(u8 l,u8 r,bool carry); u8 sub8(u8 l,u8 r,bool carry);
    u16 add16(u16 l,u16 r); u16 sub16(u16 l,u16 r);
    u8 neg8(u8 v); u8 com8(u8 v); u8 lsr8(u8 v); u8 ror8(u8 v);
    u8 asr8(u8 v); u8 asl8(u8 v); u8 rol8(u8 v); u8 dec8(u8 v); u8 inc8(u8 v);
    void tst8(u8 v); u8 clr8();
    bool cond(unsigned code) const;
    u16 direct(); u16 extended(); u16 indexed(int& extraCycles);
    u16& indexReg(unsigned r);
    int branch8(u8 op); int longBranch(u8 op);
    int unaryMem(u8 op,u16 ea); int unaryReg(u8 op,u8& reg);
    int executePage0(u8 op); int executePage10(u8 op); int executePage11(u8 op);
    int serviceIRQ(); void softwareInterrupt(u16 vector, bool setMasks);
    u16 reg16(unsigned code) const; u8 reg8(unsigned code) const;
    void setReg16(unsigned code,u16 v); void setReg8(unsigned code,u8 v);
};

} // namespace board_superpacman

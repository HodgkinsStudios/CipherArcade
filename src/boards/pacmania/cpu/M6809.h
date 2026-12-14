#pragma once

#include "../core/Types.h"

namespace board_pacmania {

class M6809 {
public:
    struct State {
        u8 a, b, dp, cc;
        u16 x, y, u, s, pc;
        bool irq, firq, nmiPending, syncWait, cwaiWait;
        u64 totalCycles;
    };

    typedef u8 (*ReadCallback)(void*, u16);
    typedef void (*WriteCallback)(void*, u16, u8);

    M6809();
    void setBus(void* context, ReadCallback read, WriteCallback write);
    void reset();
    int step();

    void setIRQ(bool asserted) { irq_ = asserted; }
    void setFIRQ(bool asserted) { firq_ = asserted; }
    void pulseNMI() { nmi_pending_ = true; }
    bool irq() const { return irq_; }
    bool firq() const { return firq_; }

    u16 pc() const { return pc_; }
    u16 s() const { return s_; }
    u64 totalCycles() const { return total_cycles_; }
    u64 unsupportedOpcodes() const { return unsupported_opcodes_; }
    State state() const;
    void setState(const State& s);

private:
    enum : u8 { C=0x01, V=0x02, Z=0x04, N=0x08, I=0x10, H=0x20, F=0x40, E=0x80 };

    u8 read8(u16 a) const;
    void write8(u16 a, u8 v);
    u16 read16(u16 a) const;
    u8 fetch8();
    u16 fetch16();

    void push8(u16& sp, u8 v);
    void push16(u16& sp, u16 v);
    u8 pull8(u16& sp);
    u16 pull16(u16& sp);
    void pushEntireState();
    int serviceInterrupts();

    u16 directEA();
    u16 extendedEA();
    u16 indexedEA();
    u16& indexReg(unsigned sel);

    void setNZ8(u8 v);
    void setNZ16(u16 v);
    u8 opAdd8(u8 lhs, u8 rhs, u8 carry, bool half);
    u8 opSub8(u8 lhs, u8 rhs, u8 borrow);
    u16 opAdd16(u16 lhs, u16 rhs);
    u16 opSub16(u16 lhs, u16 rhs);
    u8 opNeg(u8 v);
    u8 opCom(u8 v);
    u8 opLsr(u8 v);
    u8 opRor(u8 v);
    u8 opAsr(u8 v);
    u8 opAsl(u8 v);
    u8 opRol(u8 v);
    u8 opDec(u8 v);
    u8 opInc(u8 v);
    void opTst(u8 v);
    u8 opClr();

    bool branchCondition(u8 low) const;
    int executePage0(u8 op);
    int executePage10(u8 op);
    int executePage11(u8 op);
    int executeUnaryMemory(u8 op, int mode);
    int executeGroupA(u8 op, int mode);
    int executeGroupB(u8 op, int mode);
    u16 eaForMode(int mode);
    u8 operand8ForMode(int mode, u16& ea);
    u16 operand16ForMode(int mode, u16& ea);

    u16 getRegCode(u8 code, bool& is8) const;
    void setRegCode(u8 code, u16 value, bool source8);

    void* bus_context_;
    ReadCallback read_cb_;
    WriteCallback write_cb_;
    u8 a_, b_, dp_, cc_;
    u16 x_, y_, u_, s_, pc_;
    bool irq_, firq_, nmi_pending_, sync_wait_, cwai_wait_;
    u64 total_cycles_;
    u64 unsupported_opcodes_;
    int indexed_extra_;
};

} // namespace board_pacmania

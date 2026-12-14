#pragma once
#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_bubblebobble {
class Bus;

// Motorola MC6801U4 core used by the original protected Bubble Bobble PCB.
// The implementation is intentionally self-contained and models the 6801
// instruction set, internal RAM/ROM, four I/O ports and the timer registers
// exercised by the Bubble Bobble MCU program.
class M6801U4 {
public:
    struct Registers { u16 pc, sp, x; u8 a, b, cc; };

    M6801U4();
    void connectBoard(Bus* board) { board_ = board; }
    bool installROM(const std::vector<u8>& rom);
    void reset();
    void setReset(bool asserted);
    bool resetAsserted() const { return reset_asserted_; }
    void setIrq1(bool asserted) { irq1_line_ = asserted; }
    bool irq1Asserted() const { return irq1_line_; }
    void pulseIS3();
    int step();
    const Registers registers() const { return Registers{pc_,sp_,x_,a_,b_,cc_}; }
    u64 totalCycles() const { return total_cycles_; }
    u64 instructionsExecuted() const { return instructions_executed_; }
    u64 illegalOpcodesExecuted() const { return illegal_opcodes_; }
    u16 lastIllegalPC() const { return last_illegal_pc_; }
    u8 lastIllegalOpcode() const { return last_illegal_opcode_; }
    u8 readMemoryForDebug(u16 a) { return read8(a); }

private:
    enum : u8 { C=0x01, V=0x02, Z=0x04, N=0x08, I=0x10, H=0x20 };

    u8 read8(u16 a);
    void write8(u16 a,u8 v);
    u16 read16(u16 a);
    void write16(u16 a,u16 v);
    u8 fetch8();
    u16 fetch16();
    void push8(u8 v);
    void push16(u16 v);
    u8 pull8();
    u16 pull16();

    u8 readIo(u8 a);
    void writeIo(u8 a,u8 v);
    u8 readPort(unsigned n);
    void writePort(unsigned n,u8 v);
    void updatePortOutput(unsigned n);

    void setNZ8(u8 v);
    void setNZ16(u16 v);
    void setLogic8(u8 v);
    void setLogic16(u16 v);
    u8 add8(u8 lhs,u8 rhs,u8 carry,bool setHalf);
    u8 sub8(u8 lhs,u8 rhs,u8 carry);
    u16 add16(u16 lhs,u16 rhs);
    u16 sub16(u16 lhs,u16 rhs);
    u8 unary(u8 op,u8 v);
    void branch(bool take);
    u16 groupEA(unsigned mode);
    u8 groupRead8(unsigned mode,u16& ea);
    u16 groupRead16(unsigned mode,u16& ea);
    void execAGroup(u8 op);
    void execBGroup(u8 op);
    int executeOpcode(u8 op);

    int takeInterrupt(u16 vector,bool alreadyStacked=false);
    int checkInterrupts();
    void resetCore(bool powerOn);
    bool isLegalOpcode(u8 op) const;
    void noteIllegal(u16 pc,u8 op);
    void advanceTimers(int cycles);
    void rescheduleCompare(unsigned index);
    void updateTimerIrqFlags();

    static const u8 cycles_[256];

    Bus* board_;
    std::array<u8,0x1000> rom_;
    std::array<u8,0x00c0> ram_;

    u16 pc_,sp_,x_;
    u8 a_,b_,cc_;
    bool wai_,reset_asserted_,irq1_line_;
    int irq_delay_;
    u64 total_cycles_,instructions_executed_,illegal_opcodes_;
    u16 last_illegal_pc_;
    u8 last_illegal_opcode_;

    std::array<u8,4> port_ddr_,port_data_;
    u8 p3csr_,p3_in_latch_;
    bool p3_latched_,pending_isf_clear_,is3_state_;

    u8 tcsr_,pending_tcsr_,ram_ctrl_,rmcr_,trcsr_,rdr_,tdr_;
    u8 tcr2_,tsr_,pending_tsr_,counter_high_latch_;
    u32 counter_ext_;
    std::array<u16,3> output_compare_;
    std::array<u64,3> next_compare_ext_;
    u64 next_overflow_ext_;
    u16 input_capture_;
};
}

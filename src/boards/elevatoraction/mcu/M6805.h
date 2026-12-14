// Created by Jacob Hodgkins
#pragma once
#include "../core/Types.h"
#include <functional>
#include <vector>

namespace board_elevatoraction {

class M6805 {
public:
    typedef std::function<u8(int)> PortRead;
    typedef std::function<void(int,u8)> PortWrite;

    M6805();
    void loadROM(const std::vector<u8>& rom);
    void reset();
    // MC68705 device RESET: internal RAM and absolute emulation time survive.
    void softReset();
    int step();
    void setIrq(bool asserted);
    bool irq() const { return irq_line_; }
    void setPortRead(const PortRead& cb) { port_read_ = cb; }
    void setPortWrite(const PortWrite& cb) { port_write_ = cb; }

    u16 pc() const { return pc_; }
    u8 a() const { return a_; }
    u8 x() const { return x_; }
    u8 cc() const { return cc_; }
    u8 sp() const { return sp_; }
    u64 totalCycles() const { return total_cycles_; }
    u64 illegalOpcodes() const { return illegal_opcodes_; }

private:
    enum { C=0x01, Z=0x02, N=0x04, I=0x08, H=0x10 };
    enum Mode { IMM, DIR, EXT, IX2, IX1, IX };
    u8 read(u16 a);
    void write(u16 a,u8 v);
    u8 fetch8();
    u16 fetch16();
    u16 ea(Mode m);
    u8 operand(Mode m,u16& address);
    void push8(u8 v);
    u8 pull8();
    void push16(u16 v);
    u16 pull16();
    void setNZ(u8 v);
    void setNZCSub(u8 lhs,u8 rhs,u16 r);
    void setHNZCAdd(u8 lhs,u8 rhs,u16 r);
    void serviceInterrupt(u16 vector);
    void configureTimerFromMOR();
    void syncTimerIrq();
    static bool illegalHmosOpcode(u8 op);
    int executeRmw(u8 low, Mode mode, bool accumulator, bool indexReg);
    int executeAlu(u8 low, Mode mode);
    void timerAdvance(int cycles);
    void resetCore(bool cold);

    std::vector<u8> rom_;
    u8 ram_[0x70];
    u8 port_latch_[3], port_ddr_[3];
    u8 timer_data_, timer_control_, prescaler_, pcr_;
    u8 timer_divisor_, timer_source_;
    bool timer_mor_, timer_irq_;
    u8 a_,x_,cc_,sp_;
    u16 pc_;
    bool irq_line_, irq_pending_;
    u64 total_cycles_, illegal_opcodes_;
    PortRead port_read_;
    PortWrite port_write_;
};

} // namespace board_elevatoraction

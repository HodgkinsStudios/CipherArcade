#pragma once

#include "../core/Types.h"
#include <array>
#include <vector>

namespace board_mariobros {

// Intel MCS-48 compatible execution core used for Mario Bros' Mitsubishi
// M58715 sound MCU (8049-class: 128 bytes RAM, 2 KiB internal ROM).
// The actual M58715 internal ROM is undumped; MarioAudio supplies the same
// three-byte bootstrap behaviour documented by the current preservation
// driver, then executes the original external 4 KiB sound ROM.
class MCS48 {
public:
    MCS48();

    void reset();
    void setExternalROM(const std::vector<u8>* rom) { external_rom_ = rom; }

    void setTuneLatch(u8 value) { tune_latch_ = value; }
    void setP1Input(u8 value) { p1_input_ = value; }
    void setT0(bool value) { t0_ = value; }
    void setT1(bool value) { t1_ = value; }
    void setIRQ(bool value) { irq_state_ = value; }

    // Advances by MCS-48 machine cycles (oscillator / 15).
    void runCycles(int cycles);

    u8 dacValue() const { return dac_value_; }
    u8 port2Latch() const { return p2_; }
    u16 pc() const { return pc_; }
    u64 instructionsExecuted() const { return instructions_executed_; }
    u64 dacWrites() const { return dac_writes_; }
    u64 illegalOpcodes() const { return illegal_opcodes_; }

private:
    enum {
        C_FLAG = 0x80,
        A_FLAG = 0x40,
        F_FLAG = 0x20,
        B_FLAG = 0x10,
        TIMER_ENABLED = 0x01,
        COUNTER_ENABLED = 0x02
    };

    u8 fetch();
    u8 programRead(u16 address) const;
    u8 ioRead(u8 address) const;
    void ioWrite(u8 address, u8 value);
    u8 portRead(int port) const;
    void portWrite(int port, u8 value);
    bool testRead(int line) const;

    u8& reg(int index);
    const u8& reg(int index) const;
    u8 ramRead(u8 address) const { return ram_[address & 0x7f]; }
    void ramWrite(u8 address, u8 value) { ram_[address & 0x7f] = value; }

    void burn(int cycles);
    void add(u8 value, bool carry);
    void jumpPage(u16 page);
    void callPage(u16 page);
    void jumpConditional(bool condition);
    void pushPcPsw();
    void pullPc(bool restorePsw);
    void checkInterrupts();
    int executeOne();

    std::array<u8,128> ram_;
    std::array<u8,0x800> internal_rom_;
    const std::vector<u8>* external_rom_;

    u16 pc_;
    u16 prev_pc_;
    u8 a_;
    u8 psw_;
    bool f1_;
    u16 a11_;
    u8 p1_;
    u8 p2_;
    bool ea_;
    u8 timer_;
    u8 prescaler_;
    u8 t1_history_;

    bool irq_state_;
    bool irq_polled_;
    bool irq_in_progress_;
    bool timer_overflow_;
    bool timer_flag_;
    bool timer_irq_enabled_;
    bool external_irq_enabled_;
    u8 timecount_enabled_;

    u8 tune_latch_;
    u8 p1_input_;
    bool t0_;
    bool t1_;
    u8 dac_value_;

    int cycle_budget_;
    int current_instruction_cycles_;
    u64 instructions_executed_;
    u64 dac_writes_;
    u64 illegal_opcodes_;
};

} // namespace board_mariobros

// Created by Jacob Hodgkins
#pragma once

// Standalone Fujitsu MB88xx core used by the Namco 51XX/52XX/53XX/54XX devices.
// Adapted from MAME's BSD-3-Clause MB88xx core by Ernesto Corvi.
// See LICENSES/BSD-3-Clause-MB88xx.txt.

#include "../core/Types.h"
#include <array>
#include <functional>

namespace board_polepositionii {

class MB88xx {
public:
    enum class Model { MB8843, MB8844 };

    explicit MB88xx(Model model = Model::MB8843);

    void setModel(Model model) { model_ = model; }
    void setProgram(const std::array<u8, 0x400>& rom) { program_ = rom; }

    void setReadK(const std::function<u8()>& cb) { read_k_ = cb; }
    void setReadSI(const std::function<bool()>& cb) { read_si_ = cb; }
    void setReadR(const std::function<u8(int)>& cb) { read_r_ = cb; }
    void setWriteR(const std::function<void(int,u8)>& cb) { write_r_ = cb; }
    void setWriteO(const std::function<void(u8,u8)>& cb) { write_o_ = cb; }
    void setWriteP(const std::function<void(u8)>& cb) { write_p_ = cb; }

    void reset();
    void setResetLine(bool asserted);
    bool resetAsserted() const { return reset_asserted_; }

    // Logical MB88xx input levels, matching MAME's MB88XX_IRQ_LINE/TC_LINE.
    void setIrqLine(bool state);
    void setTcLine(bool state);

    // Execute one instruction and return internal MCU cycles consumed.
    int step();

    u16 pc() const { return static_cast<u16>((static_cast<u16>(pa_) << 6) | pc_); }
    u8 portO() const { return o_output_; }
    u8 pio() const { return pio_; }
    u64 executedCycles() const { return executed_cycles_; }
    u64 executedInstructions() const { return executed_instructions_; }
    u64 externalInterrupts() const { return external_interrupts_; }
    u8 debugData(u8 address) const { return data_[address & 0x3f] & 0x0f; }

private:
    static const u8 IntSerial = 0x01;
    static const u8 IntTimer = 0x02;
    static const u8 IntExternal = 0x04;
    static const int TimerPrescale = 32;

    u8 readOp(u16 address) const { return program_[address & 0x03ff]; }
    u8 readMem(u8 address) const { return data_[address & 0x3f] & 0x0f; }
    void writeMem(u8 address, u8 value) { data_[address & 0x3f] = value & 0x0f; }
    u16 getPc() const { return static_cast<u16>((static_cast<u16>(pa_) << 6) | pc_); }
    u8 getEa() const { return static_cast<u8>((x_ << 4) | y_); }
    void incPc();

    bool testSt() const { return (st_ & 1) != 0; }
    bool testZf() const { return (zf_ & 1) != 0; }
    bool testCf() const { return (cf_ & 1) != 0; }
    bool testVf() const { return (vf_ & 1) != 0; }
    bool testSf() const { return (sf_ & 1) != 0; }
    bool testIf() const { return (if_ & 1) != 0; }

    void updateStCarry(u8 value) { st_ = (value & 0x10) ? 0 : 1; }
    void updateStZero(u8 value) { st_ = (value == 0) ? 0 : 1; }
    void updateCarry(u8 value) { cf_ = ((value & 0x10) == 0) ? 0 : 1; }
    void updateZero(u8 value) { zf_ = (value != 0) ? 0 : 1; }

    u8 readR(int port) const;
    void writeR(int port, u8 value);
    void writePla(u8 index);
    void pioEnable(u8 value);
    void incrementTimer();
    void advanceSerial(int cycles);
    int burnCycles(int cycles);
    int serviceInterrupts();

    Model model_;
    std::array<u8, 0x400> program_{};
    std::array<u8, 0x40> data_{};

    u8 pc_ = 0;
    u8 pa_ = 0;
    std::array<u16, 4> sp_{{0,0,0,0}};
    u8 si_ = 0;
    u8 a_ = 0;
    u8 x_ = 0;
    u8 y_ = 0;
    u8 st_ = 1;
    u8 zf_ = 0;
    u8 cf_ = 0;
    u8 vf_ = 0;
    u8 sf_ = 0;
    u8 if_ = 0;
    u8 pio_ = 0;
    u8 th_ = 0;
    u8 tl_ = 0;
    u8 tp_ = 0;
    u8 ctr_ = 1;
    u8 sb_ = 0;
    u16 sb_count_ = 0;
    u8 o_output_ = 0;
    u8 pending_irq_ = 0;
    bool in_irq_ = false;
    bool reset_asserted_ = false;

    std::function<u8()> read_k_;
    std::function<bool()> read_si_;
    std::function<u8(int)> read_r_;
    std::function<void(int,u8)> write_r_;
    std::function<void(u8,u8)> write_o_;
    std::function<void(u8)> write_p_;

    u64 executed_cycles_ = 0;
    u64 executed_instructions_ = 0;
    u64 external_interrupts_ = 0;
};

} // namespace board_polepositionii

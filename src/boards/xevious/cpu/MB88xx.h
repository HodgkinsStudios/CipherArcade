#pragma once
// Created by Jacob Hodgkins
//
// Standalone Fujitsu MB88xx MCU core used by the Namco 50XX/51XX/54XX devices.
// The instruction semantics and timing model are adapted from the MAME MB88xx
// core (BSD-3-Clause, copyright Ernesto Corvi). See THIRD_PARTY_NOTICES.md.

#include "../core/Types.h"
#include <array>
#include <functional>
#include <vector>

namespace board_xevious {

class MB88xx {
public:
    enum class Model { MB8842, MB8843, MB8844 };
    using Read8 = std::function<u8()>;
    using Write8 = std::function<void(u8)>;
    using WriteO = std::function<void(u8,u8)>; // complete O latch + nibble mask

    explicit MB88xx(Model model = Model::MB8843);

    bool loadProgram(const u8* data, std::size_t size);
    bool loadProgram(const std::vector<u8>& data) { return loadProgram(data.data(), data.size()); }
    void reset();

    // Execute one MCU instruction. Return value is MB88xx machine cycles,
    // including interrupt-entry cycles when an interrupt is accepted.
    int step();

    // Logical interrupt/TC levels, matching MAME's MB88XX line semantics.
    void setIrq(bool asserted);
    void setTC(bool level);

    void setReadK(Read8 cb) { read_k_ = cb; }
    void setReadR(int port, Read8 cb);
    void setWriteR(int port, Write8 cb);
    void setWriteO(WriteO cb) { write_o_ = cb; }
    void setWriteP(Write8 cb) { write_p_ = cb; }

    u16 pc() const { return u16((u16(pa_) << 6) | pc_); }
    u8 accumulator() const { return a_; }
    u8 pio() const { return pio_; }
    bool irqLevel() const { return if_; }
    bool inInterrupt() const { return in_irq_; }
    u64 cycles() const { return cycles_; }
    std::size_t programSize() const { return program_size_; }

private:
    static constexpr u8 IRQ_SERIAL   = 0x01;
    static constexpr u8 IRQ_TIMER    = 0x02;
    static constexpr u8 IRQ_EXTERNAL = 0x04;
    static constexpr int TIMER_PRESCALE = 32;

    Model model_;
    std::array<u8,0x800> program_{};
    std::array<u8,0x80> data_{};
    std::size_t program_size_ = 0x400;
    std::size_t data_size_ = 0x40;

    u8 pc_=0, pa_=0;
    std::array<u16,4> sp_{{0,0,0,0}};
    u8 si_=0, a_=0, x_=0, y_=0;
    u8 st_=1, zf_=0, cf_=0, vf_=0, sf_=0, if_=0;
    u8 pio_=0, th_=0, tl_=0, tp_=0, ctr_=0;
    u8 sb_=0, o_output_=0;
    u16 sb_count_=0;
    bool serial_enabled_=false;
    u8 pending_irq_=0;
    bool in_irq_=false;
    u64 cycles_=0;

    Read8 read_k_;
    std::array<Read8,4> read_r_;
    std::array<Write8,4> write_r_;
    WriteO write_o_;
    Write8 write_p_;

    u8 readProgram(u16 address) const;
    u8 readData(u8 address) const;
    void writeData(u8 address, u8 value);
    u8 readR(int port) const;
    void writeR(int port, u8 value);
    u16 effectiveAddress() const { return u16((u16(x_) << 4) | y_); }
    void incrementPC();
    void writePLA(u8 index);
    void enablePIO(u8 value);
    void incrementTimer();
    void serialTick();
    int burnCycles(int cycles);
    void updateStCarry(int value);
    void updateStZero(int value);
    void updateCarry(int value);
    void updateZero(int value);
};

} // namespace board_xevious

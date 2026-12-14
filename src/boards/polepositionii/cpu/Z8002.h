// license:BSD-3-Clause
// Standalone Z8002 adaptation for Pole Position. Core behavior and opcode
// implementation derived from MAME's BSD-3-Clause Z8000 core by Juergen
// Buchmueller and Ernesto Corvi. Standalone adaptation: Jacob Hodgkins project.
#pragma once

#include "../core/Types.h"
#include <array>
#include <cstdarg>
#include <cstdint>

namespace board_polepositionii {

class Z8002Bus {
public:
    virtual ~Z8002Bus() {}
    virtual u8 read8(u16 address) = 0;
    virtual void write8(u16 address, u8 value) = 0;
    virtual u16 read16(u16 address) {
        return static_cast<u16>((static_cast<u16>(read8(address)) << 8) |
                                read8(static_cast<u16>(address + 1)));
    }
    virtual void write16(u16 address, u16 value) {
        write8(address, static_cast<u8>(value >> 8));
        write8(static_cast<u16>(address + 1), static_cast<u8>(value));
    }
    virtual u8 portRead8(u16) { return 0xff; }
    virtual u16 portRead16(u16 port) {
        return static_cast<u16>((static_cast<u16>(portRead8(port)) << 8) |
                                portRead8(static_cast<u16>(port + 1)));
    }
    virtual void portWrite8(u16, u8) {}
    virtual void portWrite16(u16 port, u16 value) {
        portWrite8(port, static_cast<u8>(value >> 8));
        portWrite8(static_cast<u16>(port + 1), static_cast<u8>(value));
    }
};

class Z8002 {
public:
    enum { NVI_LINE = 0, VI_LINE = 1, SEGT_LINE = 2 };

    Z8002();
    void connectBus(Z8002Bus* bus);
    void reset();
    int step();
    int runCycles(int cycles);
    void setInputLine(int line, int state);

    u16 pc() const { return static_cast<u16>(m_pc); }
    u16 fcw() const { return m_fcw; }
    u16 reg(int n) const;
    bool halted() const { return m_halt; }
    u64 totalCycles() const { return total_cycles_; }
    u64 instructionsExecuted() const { return instructions_executed_; }

private:
    static constexpr u8 Z8000_EPU     = 0x80;
    static constexpr u8 Z8000_TRAP    = 0x40;
    static constexpr u8 Z8000_NMI     = 0x20;
    static constexpr u8 Z8000_SEGTRAP = 0x10;
    static constexpr u8 Z8000_NVI     = 0x08;
    static constexpr u8 Z8000_VI      = 0x04;
    static constexpr u8 Z8000_SYSCALL = 0x02;
    static constexpr u8 Z8000_RESET   = 0x01;

    enum class Space { Program, Data, Stack };
    typedef void (Z8002::*opcode_func)();
    struct Z8000_init {
        int beg, end, step;
        int size, cycles;
        opcode_func opcode;
    };

    static const Z8000_init table[];
    u16 z8000_exec[0x10000];
    u8 z8000_zsp[256];

    union RegisterFile {
        u8 B[16];
        u16 W[16];
        u32 L[8];
        u64 Q[4];
        RegisterFile() : Q{0,0,0,0} {}
    } m_regs;

    Z8002Bus* bus_;
    u32 m_op[4];
    u32 m_ppc;
    u32 m_pc;
    u16 m_psapseg;
    u16 m_psapoff;
    u16 m_fcw;
    u16 m_refresh;
    u16 m_nspseg;
    u16 m_nspoff;
    u8 m_irq_req;
    u16 m_irq_vec;
    u32 m_op_valid;
    int m_nmi_state;
    int m_irq_state[3];
    int m_busreq_state;
    int m_busack_state;
    int m_mi;
    bool m_halt;
    int m_icount;
    const int m_vector_mult;
    Space m_program;
    Space m_data;
    Space m_stack;
    u64 total_cycles_;
    u64 instructions_executed_;

    void clearInternalState();
    void initTables();
    bool get_segmented_mode() const { return false; }
    static u32 addr_add(u32 addr, u32 addend);
    static u32 addr_sub(u32 addr, u32 subtrahend);
    u16 RDOP();
    u32 get_operand(int opnum);
    u32 get_addr_operand(int opnum);
    u32 get_raw_addr_operand(int opnum);
    u8 RDMEM_B(Space space, u32 addr);
    u16 RDMEM_W(Space space, u32 addr);
    u32 RDMEM_L(Space space, u32 addr);
    void WRMEM_B(Space space, u32 addr, u8 value);
    void WRMEM_W(Space space, u32 addr, u16 value);
    void WRMEM_L(Space space, u32 addr, u32 value);
    u8 RDPORT_B(int mode, u16 addr);
    u16 RDPORT_W(int mode, u16 addr);
    void WRPORT_B(int mode, u16 addr, u8 value);
    void WRPORT_W(int mode, u16 addr, u16 value);
    void cycles(int count);
    void PUSH_PC();
    void Interrupt();
    u32 GET_PC(u32 vec);
    u32 get_reset_pc();
    u16 GET_FCW(u32 vec);
    u32 F_SEG_Z8001() { return 0; }
    u32 PSA_ADDR() { return m_psapoff; }
    u32 read_irq_vector();
    void nsOut(int) {}
    void moOut(int) {}
    void logError(const char*, ...) const {}

#include "Z8002OpsDecl.inc"
};

} // namespace board_polepositionii

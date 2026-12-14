// license:BSD-3-Clause
// Standalone Z8002 adaptation for Pole Position. Core behavior and opcode
// implementation derived from MAME's BSD-3-Clause Z8000 core by Juergen
// Buchmueller and Ernesto Corvi. Standalone adaptation: Jacob Hodgkins project.
#include "Z8002.h"
#include <cassert>
#include <cstdio>
#include <cstring>

namespace board_polepositionii {

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define BYTE8_XOR_BE(x) ((x) ^ 7)
#define BYTE4_XOR_BE(x) ((x) ^ 3)
#define BYTE_XOR_BE(x)  ((x) ^ 1)
#else
#define BYTE8_XOR_BE(x) (x)
#define BYTE4_XOR_BE(x) (x)
#define BYTE_XOR_BE(x)  (x)
#endif

#define BIT(x,n) (((x) >> (n)) & 1)
#define LOG(...) do {} while (0)
#define CLEAR_LINE 0
#define ASSERT_LINE 1
#define RB(n)   m_regs.B[BYTE8_XOR_BE((((n) & 7) << 1) | (((n) & 8) >> 3))]
#define RW(n)   m_regs.W[BYTE4_XOR_BE(n)]
#define RL(n)   m_regs.L[BYTE_XOR_BE((n) >> 1)]
#define RQ(n)   m_regs.Q[(n) >> 2]
#define SP      15
#define RST     (PSA_ADDR() + 0)
#define EPU     (PSA_ADDR() + m_vector_mult * 0x0004)
#define TRAP    (PSA_ADDR() + m_vector_mult * 0x0008)
#define SYSCALL (PSA_ADDR() + m_vector_mult * 0x000c)
#define SEGTRAP (PSA_ADDR() + m_vector_mult * 0x0010)
#define NMI     (PSA_ADDR() + m_vector_mult * 0x0014)
#define NVI     (PSA_ADDR() + m_vector_mult * 0x0018)
#define VI      (PSA_ADDR() + m_vector_mult * 0x001c)
#define VEC00   (PSA_ADDR() + m_vector_mult * 0x001e)
#define F_SEG   0x8000
#define F_S_N   0x4000
#define F_EPU   0x2000
#define F_VIE   0x1000
#define F_NVIE  0x0800
#define F_10    0x0400
#define F_9     0x0200
#define F_8     0x0100
#define F_C     0x0080
#define F_Z     0x0040
#define F_S     0x0020
#define F_PV    0x0010
#define F_DA    0x0008
#define F_H     0x0004
#define F_1     0x0002
#define F_0     0x0001
#define OP0 0
#define OP1 1
#define OP2 2
#define NIB0 12
#define NIB1 8
#define NIB2 4
#define NIB3 0
#define S08 0x80
#define S16 0x8000
#define S32 0x80000000U
#define GET_C       ((m_fcw >> 7) & 1)
#define GET_Z       ((m_fcw >> 6) & 1)
#define GET_S       ((m_fcw >> 5) & 1)
#define GET_PV      ((m_fcw >> 4) & 1)
#define GET_DA      ((m_fcw >> 3) & 1)
#define GET_H       ((m_fcw >> 2) & 1)
#define CLR_C       m_fcw &= ~F_C
#define CLR_Z       m_fcw &= ~F_Z
#define CLR_S       m_fcw &= ~F_S
#define CLR_P       m_fcw &= ~F_PV
#define CLR_V       m_fcw &= ~F_PV
#define CLR_DA      m_fcw &= ~F_DA
#define CLR_H       m_fcw &= ~F_H
#define CLR_CZS     m_fcw &= ~(F_C|F_Z|F_S)
#define CLR_CZSP    m_fcw &= ~(F_C|F_Z|F_S|F_PV)
#define CLR_CZSV    m_fcw &= ~(F_C|F_Z|F_S|F_PV)
#define CLR_CZSVH   m_fcw &= ~(F_C|F_Z|F_S|F_PV|F_H)
#define CLR_CZSVDH  m_fcw &= ~(F_C|F_Z|F_S|F_PV|F_DA|F_H)
#define CLR_ZS      m_fcw &= ~(F_Z|F_S)
#define CLR_ZSV     m_fcw &= ~(F_Z|F_S|F_PV)
#define CLR_ZSP     m_fcw &= ~(F_Z|F_S|F_PV)
#define SET_C       m_fcw |= F_C
#define SET_Z       m_fcw |= F_Z
#define SET_S       m_fcw |= F_S
#define SET_P       m_fcw |= F_PV
#define SET_V       m_fcw |= F_PV
#define SET_DA      m_fcw |= F_DA
#define SET_H       m_fcw |= F_H
#define SET_SC      m_fcw |= F_C | F_S
#define CC0 (0)
#define CC1 (GET_PV^GET_S)
#define CC2 (GET_Z|(GET_PV^GET_S))
#define CC3 (GET_Z|GET_C)
#define CC4 GET_PV
#define CC5 GET_S
#define CC6 GET_Z
#define CC7 GET_C
#define CC8 (1)
#define CC9 !(GET_PV^GET_S)
#define CCA !(GET_Z|(GET_PV^GET_S))
#define CCB !(GET_Z|GET_C)
#define CCC !GET_PV
#define CCD !GET_S
#define CCE !GET_Z
#define CCF !GET_C
#define GET_BIT(o)      u16 bit = 1 << (get_operand(o) & 15)
#define GET_CCC(o,s)    u8 cc = (get_operand(o) >> (s)) & 15
#define GET_DST(o,s)    u8 dst = (get_operand(o) >> (s)) & 15
#define GET_SRC(o,s)    u8 src = (get_operand(o) >> (s)) & 15
#define GET_IDX(o,s)    u8 idx = (get_operand(o) >> (s)) & 15
#define GET_CNT(o,s)    int8_t cnt = (get_operand(o) >> (s)) & 15
#define GET_IMM4(o,s)   u8 imm4 = (get_operand(o) >> (s)) & 15
#define GET_I4M1(o,s)   u8 i4p1 = ((get_operand(o) >> (s)) & 15) + 1
#define GET_IMM1(o,s)   u8 imm1 = (get_operand(o) >> (s)) & 2
#define GET_IMM2(o,s)   u8 imm2 = (get_operand(o) >> (s)) & 3
#define GET_IMM3(o,s)   u8 imm3 = (get_operand(o) >> (s)) & 7
#define GET_IMM8(o)     u8 imm8 = static_cast<u8>(get_operand(o))
#define GET_IMM16(o)    u16 imm16 = static_cast<u16>(get_operand(o))
#define GET_IDX16(o)    u32 idx16 = get_operand(o)
#define GET_IMM32       u32 imm32 = get_operand(1); imm32 = (imm32 << 16) + get_operand(2)
#define GET_DSP7        u8 dsp7 = get_operand(0) & 127
#define GET_DSP8        int8_t dsp8 = static_cast<int8_t>(get_operand(0))
#define GET_DSP16       u16 tmp16 = static_cast<u16>(get_operand(1)); u32 dsp16 = addr_add(m_pc, static_cast<int16_t>(tmp16))
#define GET_ADDR(o)     u32 addr = get_addr_operand(o)
#define GET_ADDR_RAW(o) u32 addr = get_raw_addr_operand(o)

Z8002::Z8002()
    : bus_(nullptr), m_ppc(0), m_pc(0), m_psapseg(0), m_psapoff(0), m_fcw(0),
      m_refresh(0), m_nspseg(0), m_nspoff(0), m_irq_req(0), m_irq_vec(0),
      m_op_valid(0), m_nmi_state(0), m_busreq_state(0), m_busack_state(0),
      m_mi(0), m_halt(false), m_icount(0), m_vector_mult(1),
      m_program(Space::Program), m_data(Space::Data), m_stack(Space::Stack),
      total_cycles_(0), instructions_executed_(0) {
    m_irq_state[0] = m_irq_state[1] = m_irq_state[2] = 0;
    m_op[0] = m_op[1] = m_op[2] = m_op[3] = 0;
    initTables();
}

void Z8002::connectBus(Z8002Bus* bus) { bus_ = bus; }

void Z8002::clearInternalState() {
    m_op[0] = m_op[1] = m_op[2] = m_op[3] = 0;
    m_ppc = m_pc = 0;
    m_psapseg = m_psapoff = m_fcw = m_refresh = m_nspseg = m_nspoff = 0;
    m_irq_req = 0; m_irq_vec = 0; m_op_valid = 0;
    m_regs.Q[0] = m_regs.Q[1] = m_regs.Q[2] = m_regs.Q[3] = 0;
    m_nmi_state = 0;
    m_irq_state[0] = m_irq_state[1] = m_irq_state[2] = 0;
    m_busreq_state = m_busack_state = 0;
    m_halt = false; m_icount = 0;
    total_cycles_ = instructions_executed_ = 0;
}

void Z8002::initTables() {
    for (int i = 0; i < 256; ++i)
        z8000_zsp[i] = ((i == 0) ? F_Z : 0) | ((i & 128) ? F_S : 0) |
                         (((((i>>7)^(i>>6)^(i>>5)^(i>>4)^(i>>3)^(i>>2)^(i>>1)^i) & 1) == 0) ? F_PV : 0);
    for (int i = 0; i < 0x10000; ++i) z8000_exec[i] = 0;
    for (const Z8000_init* opc = table; opc->size; ++opc)
        for (u32 val = static_cast<u32>(opc->beg); val <= static_cast<u32>(opc->end); val += static_cast<u32>(opc->step))
            z8000_exec[val] = static_cast<u16>(opc - table);
}

void Z8002::reset() {
    clearInternalState();
    m_irq_req |= Z8000_RESET;
    m_refresh &= 0x7fff;
    m_halt = false;
}

u16 Z8002::reg(int n) const {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    return m_regs.W[(n & 15) ^ 3];
#else
    return m_regs.W[n & 15];
#endif
}

u32 Z8002::addr_add(u32 addr, u32 addend) { return (addr & 0xffff0000U) | ((addr + addend) & 0xffffU); }
u32 Z8002::addr_sub(u32 addr, u32 subtrahend) { return (addr & 0xffff0000U) | ((addr - subtrahend) & 0xffffU); }

u16 Z8002::RDOP() { u16 r = bus_ ? bus_->read16(static_cast<u16>(m_pc)) : 0xffff; m_pc = (m_pc + 2) & 0xffff; return r; }
u32 Z8002::get_operand(int opnum) {
    for (int i=0;i<opnum;i++) assert(m_op_valid & (1U<<i));
    if (!(m_op_valid & (1U<<opnum))) { m_op[opnum]=RDOP(); m_op_valid |= 1U<<opnum; }
    return m_op[opnum];
}
u32 Z8002::get_addr_operand(int opnum) { return get_operand(opnum); }
u32 Z8002::get_raw_addr_operand(int opnum) { return get_operand(opnum); }

u8 Z8002::RDMEM_B(Space, u32 addr) { return bus_ ? bus_->read8(static_cast<u16>(addr)) : 0xff; }
u16 Z8002::RDMEM_W(Space, u32 addr) { addr &= ~1U; return bus_ ? bus_->read16(static_cast<u16>(addr)) : 0xffff; }
u32 Z8002::RDMEM_L(Space s, u32 addr) { addr &= ~1U; return (static_cast<u32>(RDMEM_W(s,addr))<<16) | RDMEM_W(s,addr_add(addr,2)); }
void Z8002::WRMEM_B(Space, u32 addr, u8 v) { if (bus_) bus_->write8(static_cast<u16>(addr),v); }
void Z8002::WRMEM_W(Space, u32 addr, u16 v) { addr &= ~1U; if (bus_) bus_->write16(static_cast<u16>(addr),v); }
void Z8002::WRMEM_L(Space s, u32 addr, u32 v) { addr &= ~1U; WRMEM_W(s,addr,static_cast<u16>(v>>16)); WRMEM_W(s,addr_add(addr,2),static_cast<u16>(v)); }
u8 Z8002::RDPORT_B(int, u16 a) { return bus_ ? bus_->portRead8(a) : 0xff; }
u16 Z8002::RDPORT_W(int, u16 a) { return bus_ ? bus_->portRead16(a) : 0xffff; }
void Z8002::WRPORT_B(int, u16 a, u8 v) { if (bus_) bus_->portWrite8(a,v); }
void Z8002::WRPORT_W(int, u16 a, u16 v) { if (bus_) bus_->portWrite16(a,v); }
void Z8002::cycles(int c) { m_icount -= c; }
void Z8002::PUSH_PC() { PUSHW(SP, static_cast<u16>(m_pc)); }
u32 Z8002::GET_PC(u32 vec) { return RDMEM_W(m_data, vec + 2); }
u32 Z8002::get_reset_pc() { return RDMEM_W(m_program, 4); }
u16 Z8002::GET_FCW(u32 vec) { return RDMEM_W(m_data, vec); }
u32 Z8002::read_irq_vector() { return RDMEM_W(m_data, VEC00 + 2 * (m_irq_vec & 0xff)); }

void Z8002::Interrupt() {
    u16 fcw = m_fcw;
    if (m_irq_req & Z8000_RESET) {
        m_pc = get_reset_pc();
        m_irq_req &= Z8000_NVI | Z8000_VI;
        CHANGE_FCW(RDMEM_W(m_program, 2));
    } else if (m_irq_req & Z8000_EPU) {
        CHANGE_FCW(fcw | F_S_N); PUSH_PC(); PUSHW(SP,fcw); PUSHW(SP,static_cast<u16>(m_op[0]));
        m_pc=GET_PC(EPU); m_irq_req &= ~Z8000_EPU; CHANGE_FCW(GET_FCW(EPU));
    } else if (m_irq_req & Z8000_TRAP) {
        CHANGE_FCW(fcw | F_S_N); PUSH_PC(); PUSHW(SP,fcw); PUSHW(SP,static_cast<u16>(m_op[0]));
        m_pc=GET_PC(TRAP); m_irq_req &= ~Z8000_TRAP; CHANGE_FCW(GET_FCW(TRAP));
    } else if (m_irq_req & Z8000_SYSCALL) {
        CHANGE_FCW(fcw | F_S_N); PUSH_PC(); PUSHW(SP,fcw); PUSHW(SP,static_cast<u16>(m_op[0]));
        m_pc=GET_PC(SYSCALL); m_irq_req &= ~Z8000_SYSCALL; CHANGE_FCW(GET_FCW(SYSCALL));
    } else if ((m_irq_req & Z8000_VI) && (m_fcw & F_VIE)) {
        m_irq_vec=0xffff; m_halt=false; CHANGE_FCW(fcw|F_S_N); PUSH_PC(); PUSHW(SP,fcw); PUSHW(SP,m_irq_vec);
        m_pc=read_irq_vector(); m_irq_req &= ~Z8000_VI; CHANGE_FCW(GET_FCW(VI));
    } else if ((m_irq_req & Z8000_NVI) && (m_fcw & F_NVIE)) {
        m_irq_vec=0xffff; m_halt=false; CHANGE_FCW(fcw|F_S_N); PUSH_PC(); PUSHW(SP,fcw); PUSHW(SP,m_irq_vec);
        m_pc=GET_PC(NVI); m_irq_req &= ~Z8000_NVI; CHANGE_FCW(GET_FCW(NVI));
    }
}

void Z8002::setInputLine(int line, int state) {
    if (line < 0 || line >= 3) return;
    m_irq_state[line] = state;
    if (line == NVI_LINE) {
        if (state == CLEAR_LINE) { if (!(m_fcw & F_NVIE)) m_irq_req &= ~Z8000_NVI; }
        else if (m_fcw & F_NVIE) m_irq_req |= Z8000_NVI;
    } else if (line == VI_LINE) {
        if (state == CLEAR_LINE) { if (!(m_fcw & F_VIE)) m_irq_req &= ~Z8000_VI; }
        else if (m_fcw & F_VIE) m_irq_req |= Z8000_VI;
    } else {
        if (state == CLEAR_LINE) m_irq_req &= ~Z8000_SEGTRAP; else m_irq_req |= Z8000_SEGTRAP;
    }
}

int Z8002::step() {
    if (!bus_) return 0;
    const int start = 2000;
    m_icount = start;
    if (m_irq_req) Interrupt();
    m_ppc = m_pc;
    if (m_halt) { m_icount -= 2; }
    else {
        m_op[0]=RDOP(); m_op_valid=1;
        const Z8000_init& ex=table[z8000_exec[m_op[0]]];
        m_icount -= ex.cycles;
        (this->*ex.opcode)();
        m_op_valid=0;
        ++instructions_executed_;
    }
    int used = start - m_icount;
    if (used <= 0) used = 1;
    total_cycles_ += static_cast<u64>(used);
    return used;
}

int Z8002::runCycles(int budget) {
    int used=0;
    while (used < budget) { int n=step(); if(n<=0) break; used += n; }
    return used;
}

#include "Z8002Ops.hxx"
#include "Z8002Table.hxx"

#undef RB
#undef RW
#undef RL
#undef RQ
#undef SP
#undef BIT
#undef CLEAR_LINE
#undef ASSERT_LINE

} // namespace board_polepositionii

#pragma once

// Created by Jacob Hodgkins

#include "../core/Types.h"
#include <string>

namespace board_qbert {

class I8088Bus {
public:
    virtual ~I8088Bus() {}
    virtual u8 cpuRead8(u32 address) = 0;
    virtual void cpuWrite8(u32 address, u8 value) = 0;
};

class I8088 {
public:
    I8088();
    void connectBus(I8088Bus* bus) { bus_ = bus; }
    void reset();
    int step();
    void nmi();

    u16 ax() const { return r_[0]; }
    u16 cx() const { return r_[1]; }
    u16 dx() const { return r_[2]; }
    u16 bx() const { return r_[3]; }
    u16 sp() const { return r_[4]; }
    u16 bp() const { return r_[5]; }
    u16 si() const { return r_[6]; }
    u16 di() const { return r_[7]; }
    u16 es() const { return s_[0]; }
    u16 cs() const { return s_[1]; }
    u16 ss() const { return s_[2]; }
    u16 ds() const { return s_[3]; }
    u16 ip() const { return ip_; }
    u16 flags() const { return flags_ | 0x0002; }
    u64 totalCycles() const { return total_cycles_; }
    bool halted() const { return halted_; }
    u8 lastOpcode() const { return last_opcode_; }
    u64 unsupportedOpcodeCount() const { return unsupported_count_; }

private:
    enum Flag { CF=0x0001, PF=0x0004, AF=0x0010, ZF=0x0040, SF=0x0080,
                TF=0x0100, IF=0x0200, DF=0x0400, OF=0x0800 };
    enum Seg { ES=0, CS=1, SS=2, DS=3 };

    struct EA { bool reg; u8 rm; u32 address; };

    u8 rb(u32 a); u16 rw(u32 a); void wb(u32 a,u8 v); void ww(u32 a,u16 v);
    u8 fetch8(); u16 fetch16();
    u32 linear(u16 seg,u16 off) const { return ((static_cast<u32>(seg)<<4)+off) & 0xfffff; }
    void push(u16 v); u16 pop();
    u8 get8(int i) const; void set8(int i,u8 v);
    EA decodeEA(u8 modrm); u8 readRM8(const EA& e); u16 readRM16(const EA& e);
    void writeRM8(const EA& e,u8 v); void writeRM16(const EA& e,u16 v);
    u16 defaultSegForRM(u8 mod, u8 rm) const;
    bool parity(u8 v) const;
    void setSZP8(u8 v); void setSZP16(u16 v);
    u8 add8(u8 a,u8 b,u8 c=0); u16 add16(u16 a,u16 b,u16 c=0);
    u8 sub8(u8 a,u8 b,u8 c=0); u16 sub16(u16 a,u16 b,u16 c=0);
    void logic8(u8 v); void logic16(u16 v);
    bool cond(int n) const;
    void interrupt(u8 vector, bool clearIf=true);
    int execOpcode(u8 op, int repPrefix);
    int shift8(u8 sub,u8& v,unsigned count); int shift16(u8 sub,u16& v,unsigned count);
    void mul8(u8 v); void mul16(u16 v); void imul8(u8 v); void imul16(u16 v);
    void div8(u8 v); void div16(u16 v); void idiv8(u8 v); void idiv16(u16 v);

    I8088Bus* bus_;
    u16 r_[8]; // AX CX DX BX SP BP SI DI
    u16 s_[4]; // ES CS SS DS
    u16 ip_, flags_;
    int seg_override_;
    bool halted_;
    bool nmi_pending_;
    bool rep_continuation_;
    bool current_rep_continuation_;
    u16 instruction_start_ip_;
    u64 total_cycles_, unsupported_count_;
    u8 last_opcode_;
};

} // namespace board_qbert

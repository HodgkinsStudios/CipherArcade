#pragma once
#include "../core/Types.h"
#include <functional>

namespace board_qix {
class M6809 {
public:
    using Read = std::function<u8(u16)>;
    using Write = std::function<void(u16,u8)>;
    M6809();
    void connect(Read r, Write w);
    void reset();
    int step();
    void setIRQ(bool v){ irq_=v; }
    void setFIRQ(bool v){ firq_=v; }
    void pulseNMI(){ nmi_pending_=true; }
    u16 pc() const { return pc_; }
    u16 x() const { return x_; } u16 y() const { return y_; }
    u16 u() const { return u_; } u16 s() const { return s_; }
    u8 a() const { return a_; } u8 b() const { return b_; }
    u8 cc() const { return cc_; } u8 dp() const { return dp_; }
    u64 totalCycles() const { return cycles_; }
    u64 unsupportedOpcodes() const { return unsupported_opcodes_; }
private:
    enum { C=0x01,V=0x02,Z=0x04,N=0x08,I=0x10,H=0x20,F=0x40,E=0x80 };
    Read rd_; Write wr_;
    u8 a_,b_,dp_,cc_; u16 x_,y_,u_,s_,pc_; u64 cycles_, unsupported_opcodes_;
    bool irq_,firq_,nmi_pending_,sync_wait_,cwai_wait_;
    u8 r8(u16 a){ return rd_?rd_(a):0xff; } void w8(u16 a,u8 v){ if(wr_)wr_(a,v); }
    u16 r16(u16 a){ return (u16(r8(a))<<8)|r8(u16(a+1)); }
    u8 fetch8(){ return r8(pc_++); } u16 fetch16(){ u16 v=(u16(fetch8())<<8); return v|fetch8(); }
    void push8(u16& sp,u8 v){ w8(--sp,v); }
    void push16(u16& sp,u16 v){ push8(sp,u8(v)); push8(sp,u8(v>>8)); }
    u8 pull8(u16& sp){ return r8(sp++); }
    u16 pull16(u16& sp){ u16 v=u16(pull8(sp))<<8; return v|pull8(sp); }
    void setNZ8(u8 v); void setNZ16(u16 v);
    u8 add8(u8 p,u8 q,bool carry); u8 sub8(u8 p,u8 q,bool carry);
    u16 add16(u16 p,u16 q); u16 sub16(u16 p,u16 q);
    u8 neg8(u8 v); u8 inc8(u8 v); u8 dec8(u8 v); u8 asl8(u8 v); u8 lsr8(u8 v); u8 asr8(u8 v); u8 rol8(u8 v); u8 ror8(u8 v);
    bool cond(int n) const;
    u16 direct(); u16 extended(); u16 indexed(int& extra);
    int unaryMem(u8 op,u16 ea); int unaryReg(u8 op,u8& r);
    int execPage(u8 page,u8 op);
    u16& idxReg(int code);
    u16 getReg16(int code) const; u8 getReg8(int code) const; void setReg16(int code,u16 v); void setReg8(int code,u8 v);
    void fullStack(u16& sp); void interruptFull(u16 vector); void interruptFast();
};
}

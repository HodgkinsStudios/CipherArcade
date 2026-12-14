#pragma once
#include "../core/Types.h"

namespace board_pacland {

class M6809Bus {
public:
    virtual ~M6809Bus() {}
    virtual u8 read6809(u16 a)=0;
    virtual void write6809(u16 a,u8 v)=0;
};

class M6809 {
public:
    M6809();
    void connect(M6809Bus* bus) { bus_=bus; }
    void reset();
    int run(int cycles);
    int step();
    void setIRQ(bool v) { irq_=v; }
    void setFIRQ(bool v) { firq_=v; }
    u16 pc() const { return pc_; }
    u16 s() const { return s_; } u16 u() const { return u_; }
    u16 x() const { return x_; } u16 y() const { return y_; }
    u8 a() const { return a_; } u8 b() const { return b_; }
    u8 dp() const { return dp_; } u8 cc() const { return cc_; }
    u64 totalCycles() const { return total_cycles_; }
    u64 illegalCount() const { return illegal_count_; }

private:
    enum { C=1,V=2,Z=4,N=8,I=0x10,H=0x20,F=0x40,E=0x80 };
    u8 rd(u16 a); void wr(u16 a,u8 v); u16 rd16(u16 a);
    u8 fetch8(); u16 fetch16();
    void push8(u16& sp,u8 v); void push16(u16& sp,u16 v); u8 pull8(u16& sp); u16 pull16(u16& sp);
    u16 direct(); u16 indexed(int& extra);
    u16& indexReg(unsigned n);
    bool cond(unsigned c) const;
    void setNZ8(u8 v); void setNZ16(u16 v);
    u8 neg8(u8 v); u8 com8(u8 v); u8 lsr8(u8 v); u8 ror8(u8 v); u8 asr8(u8 v);
    u8 asl8(u8 v); u8 rol8(u8 v); u8 dec8(u8 v); u8 inc8(u8 v); void tst8(u8 v); u8 clr8();
    u8 sub8(u8 a,u8 b,unsigned borrow=0); u16 sub16(u16 a,u16 b); u8 add8(u8 a,u8 b,unsigned carry=0); u16 add16(u16 a,u16 b);
    u8 logic8(u8 v); u16 load16(u16 v);
    void interrupt(u16 vector,bool fast);
    int executePrefix10(); int executePrefix11();
    int groupA(u8 op,int mode); int groupB(u8 op,int mode);
    u16 eaForMode(int mode,int& extra);
    u8 readForMode(int mode,u16& ea,int& extra); u16 read16ForMode(int mode,u16& ea,int& extra);
    unsigned getRegCode(unsigned code,bool& wide) const; void setRegCode(unsigned code,unsigned value,bool wide);

    M6809Bus* bus_;
    u16 pc_,s_,u_,x_,y_; u8 a_,b_,dp_,cc_;
    bool irq_,firq_,sync_,cwai_;
    u64 total_cycles_,illegal_count_;
};

} // namespace board_pacland

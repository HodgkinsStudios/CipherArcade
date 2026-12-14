#pragma once
#include "../core/Types.h"
#include <array>

namespace board_pacland {

class HD63701Bus {
public:
    virtual ~HD63701Bus() {}
    virtual u8 read63701(u16 a)=0;
    virtual void write63701(u16 a,u8 v)=0;
    virtual u8 read63701Port1()=0;
    virtual u8 read63701Port2()=0;
    virtual void write63701Port1(u8 v)=0;
    virtual void write63701Port2(u8 v)=0;
};

class HD63701 {
public:
    HD63701();
    void connect(HD63701Bus* bus){bus_=bus;}
    void reset();
    int step();
    int run(int cycles);
    void setIRQ(bool v){irq_=v;}
    void setReset(bool asserted);
    bool resetAsserted() const { return reset_line_; }
    u16 pc() const { return pc_; }
    u16 x() const { return x_; }
    u16 sp() const { return sp_; }
    u8 a() const { return a_; }
    u8 b() const { return b_; }
    u8 cc() const { return cc_; }
    u8 debugRead(u16 a) { return rd(a); }
    u64 trapCount() const { return trap_count_; }
    void debugWrite(u16 a,u8 v) { wr(a,v); }

private:
    enum { C=1,V=2,Z=4,N=8,I=0x10,H=0x20 };
    u8 rd(u16 a); void wr(u16 a,u8 v); u16 rd16(u16 a);
    u8 internalRead(u8 a); void internalWrite(u8 a,u8 v);
    u8 f8();u16 f16();
    void push8(u8 v);void push16(u16 v);u8 pull8();u16 pull16();
    void setNZ8(u8 v);void setNZ16(u16 v);
    u8 sub8(u8 a,u8 b,unsigned br=0);u16 sub16(u16 a,u16 b);u8 add8(u8 a,u8 b,unsigned ci=0);u16 add16(u16 a,u16 b);
    u8 logic8(u8 v);u16 logic16(u16 v);
    u8 neg8(u8 v);u8 com8(u8 v);u8 lsr8(u8 v);u8 ror8(u8 v);u8 asr8(u8 v);u8 asl8(u8 v);u8 rol8(u8 v);u8 dec8(u8 v);u8 inc8(u8 v);void tst8(u8 v);u8 clr8();
    bool branchCond(unsigned c) const;
    u16 ea(int mode);u8 rv(int mode,u16& a);u16 rw(int mode,u16& a);
    int groupA(u8 op,int mode);int groupB(u8 op,int mode);
    void takeIRQ(u16 vector);
    void advanceTimer(int cycles);

    HD63701Bus* bus_;
    u16 pc_,sp_,x_;u8 a_,b_,cc_;
    std::array<u8,0x80> iram_;
    std::array<u8,0x20> regs_;
    u16 timer_,output_compare_,input_capture_;
    bool irq_,reset_line_,wai_,slp_;
    bool port2_written_;
    u8 pending_tcsr_;
    unsigned irq_delay_;
    u64 trap_count_;
};

} // namespace board_pacland
